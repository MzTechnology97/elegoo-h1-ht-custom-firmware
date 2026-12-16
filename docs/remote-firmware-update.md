# GD32 remote firmware update feasibility (design only)

## Current facts
The SPA001-MB V1.2 has a GD32F303VET6 (512 KiB flash, 64 KiB SRAM). The custom firmware runs at 0x08008000. The existing ESPHome UART uses SWD pins PA14 (dryer TX) and PA13 (dryer RX) at 9600 8N1. UART mode deliberately disables SWJ. The stock loader is reserved at 0x08000000–0x08007FFF; the journal is 0x08047000–0x08047FFF. The upper 224 KiB (0x08048000–0x0807FFFF) is not used by the current linker layout. The R3 raw image is about 235,200 bytes (230 KiB), larger than this free area (229376 bytes). A full raw A/B scheme does not fit without changing the layout or reducing the image. Existing SD packages contain a padded binary extending across the journal; do not program that padded file over SWD. Only use the unpadded application binary and explicitly allowed application range.

The GD32 ROM USART0 bootloader is on PA9/PA10 (already fan tachometer and buzzer), not the header UART. BOOT configuration and additional wiring would be needed. No confirmed serial command to the original microSD loader is documented. The SD slot is on the mainboard; pin mapping and a safe filesystem writer have not been established.

References:
- [GigaDevice AN053 hardware guide, sections 2.4 and 2.6](https://www.gd32mcu.com/data/documents/applicationNote/AN053%20GD32F30x_GD32F403%20Hardware%20Development%20Guide_Rev1.3.pdf)
- [wireless-esp8266-dap](https://github.com/windowsair/wireless-esp8266-dap) and [blackmagic-espidf](https://github.com/walmis/blackmagic-espidf) demonstrate ESP8266 SWD probes. Neither is validated for this dryer or integrated with our ESPHome gateway.

## Preferred feasibility path: SWD, with a controlled reset
Use the ESP as a dedicated, authenticated application-only programmer when an update is explicitly requested. Reuse PA13/PA14 (D2/D1 respectively), but in SWD mode PA14 is clock from the ESP and PA13 is bidirectional. Add access to NRST via an appropriate open-drain/reset circuit (e.g. a spare non-strap GPIO such as D5, subject to board and isolation checks). This is a proposed hardware change, not the current UART wiring. Never drive SWCLK while the GD32 UART TX is still driving PA14. A normal one-way UART isolator will not work for bidirectional SWD; engineer isolation or a suitable bidirectional interface, and verify power/backfeed and reset state. Do not expose debug access over a public network.

Proposed sequence:
1. Require idle, cooled dryer, no outstanding cycle, local maintenance permission and independent confirmation of heater/motor safe state. Do not halt a heating controller while its outputs are active.
2. Stage and authenticate a board-specific firmware image and manifest on the ESP or trusted host, verify signature/hash/length/vector range. Check available ESP filesystem space; do not assume all 4 MiB is available.
3. Disable UART, release pins to high impedance, assert/reset and connect under reset with verified SWD ownership and safe outputs. Validate chip identity and flash protection. Read and preserve journal, bootloader and a recovery image before destructive operations. Do not mass erase, modify option bytes or unlock read protection automatically.
4. Program only the allowed application pages from 0x08008000 up to but not including 0x08047000. Verify readback against the authenticated image; fail closed on any mismatch. Preserve the stock loader and journal. The raw BIN is not the padded SD image.
5. Release reset, restore UART only after the target is no longer in debug mode; check firmware version, watchdog, sensors, interlocks and valid telemetry. Do not auto-start drying as part of update. If programming is interrupted, keep the target safe and allow authenticated retry/recovery through SWD or physical SD.
6. Physical validation: first use a spare/disconnected board with heater power physically isolated, then supervised appliance tests for pin contention, brownouts, output state during reset/halt, recovery after interruption and bootloader compatibility.

An ESPHome OTA action updates the ESP itself only. A custom ESPHome component or separate programmer integration is needed for GD32 updates; no update action or flasher is enabled in R3.

## Alternative: four-wire UART-only update
A compressed staging image may fit in the unused 224 KiB, but this alone is not fail-safe. A persistent recovery updater, authenticated manifest, power-fail-safe progress journal and verified flash/RAM execution path would be required. The updater must survive partial application erasure and remain reachable after power loss; the stock loader behavior and upper-flash execution constraints need validation. A permanent SD card with a custom filesystem writer is another possibility, but not verified on this board. Do not replace the stock loader or add self-erasing update code until these prerequisites are proven.

## Implementation status
Feasibility review only; no GD32 flash operation, no change to the stock loader, no remote flasher installed, no automatic firmware update. Retain the SD recovery route.

## ESPHome component and Home Assistant contract (proposed)

Implement an optional external component in the fork, for example `esphome/components/h1ht_updater/`, with configuration validation/code generation, target-independent update state machine, GD32 SWD backend and host-side tests. The shared gateway must expose a UART suspend/resume interface and a maintenance lock. Do not have the UART logger/driver and SWD backend access pins concurrently. The ESP8266 has limited RAM: use bounded chunks, yield to Wi-Fi/watchdog, and use an adequately sized staging partition or trusted authenticated LAN host. Verify free heap and flash layout before download. Standard ESPHome OTA is independent; do not allow it to run simultaneously with a target update.

A dedicated Home Assistant Update entity should report current and available GD32 build versions, release notes and URL, progress and state, last error, blocked reason and recovery requirement. Add separate diagnostic entities for programmer availability and update state. Poll signed metadata on a configurable cadence (initial proposal 6 h); do not auto-install. Manual install is subject to local maintenance authorization, a safe target and authenticated image. HA disconnection does not mean authorization to restart or enable heat. Explicit recovery/retry action must not reuse expired or unverified authorization. See [HA guide](home-assistant.md).

### Release contract and versioning

Publish GitHub Release assets from a reviewed tag, not arbitrary latest branch contents. Suggested assets:

| Asset | Purpose |
| --- | --- |
| ELEGOO_H1_HT_Beta_0.21_Remote-Rx.zip | Conventional SD recovery/update package |
| h1ht-application.bin | Raw, unpadded GD32 app |
| manifest.json | Schema, version, board, flash bounds, byte size, SHA-256, compatibility, artifact URL |
| manifest.sig | Detached digital signature over exact manifest bytes |

Use monotonic build numbers or explicit semantic ordering; never lexically compare version strings (R10 vs R9). The application must report its exact version/build and supported protocol/capability flags, not merely infer version from the UART protocol number. Example manifest shape (illustrative, no actual download or signature):
```json
{
  "schema": 1,
  "board": "SPA001-MB V1.2",
  "mcu": "GD32F303VET6",
  "version": "0.21-R6",
  "build": 6,
  "protocol_min": 3,
  "application_base": "0x08008000",
  "application_limit_exclusive": "0x08047000",
  "image": "h1ht-application.bin",
  "size": null,
  "sha256": null,
  "release_notes": "Release-specific changes"
}
```
Real releases must have valid non-null length/hash and authenticated exact bytes; enforce board/chip compatibility, length and address checks, vector sanity, signed manifest, and anti-downgrade policy. Choose the signature algorithm after ESP8266 feasibility tests; prefer a standard asymmetric verification library, public key pinned in updater, signing key never stored in firmware or repository. TLS verification remains enabled; do not trust a hash fetched from the same untrusted source without signature verification. CI builds/tests GD32, generates raw/SD assets and manifest, signs through a protected release workflow with explicit approval. Avoid automatic signing on pull requests. Establish key rotation/revocation and explicitly authorized recovery policy.

### State machine and failure semantics

| State | Required behavior |
| --- | --- |
| IDLE / CHECK | Normal UART; check metadata without altering dryer |
| AVAILABLE / BLOCKED | Offer manual update or explain incompatibility, busy state, hot target, lack of resources/permission |
| STAGE / VERIFY | Download complete bounded image and authenticate before destructive operations; safe to cancel |
| MAINTENANCE | Confirm no active/recovery cycle, safe temperature, outputs inhibited, independent safety mechanism and local maintenance authorization |
| CONNECT / BACKUP | Release UART pins, verified reset/SWD ownership, read identity and preserve loader/journal/recovery image |
| PROGRAM / VERIFY FLASH | Only app pages; bounded retries, readback; prevent heating and conflicting operations |
| REBOOT / HEALTH CHECK | Restore UART safely, verify build identity/watchdog/sensor validity; never initiate drying |
| COMPLETE | Report actual installed version; release maintenance only after health checks |
| RECOVERY REQUIRED | After destructive failure, keep safe outputs independent of ESP, no ordinary operation; authorized retry or SD fallback |

Cancellation is safe before destructive work. After erasure, do not offer ordinary cancel-and-resume; transition to recovery. Persist minimal recovery metadata without excessive ESP flash writes. The target must remain safe even if ESP power is lost; a software flag or reset driven by an unpowered ESP is not sufficient. Validate a hardware-safe reset/hold strategy before implementation. If that cannot be proven, restrict updater to a physically isolated bench setup. An old application may already be erased; do not claim automatic rollback unless a complete verified recovery image and a tested recovery process exist.

### Qualification matrix

- Reject wrong board, MCU, incompatible protocol, out-of-range address, invalid vectors, forged signature, modified/truncated image, unauthorized downgrade.
- Verify pin directions under UART operation, reset, debug connect and return to UART; no PA14 contention or unintended reset at ESP boot.
- Measure safe heater, fan and motor state during halt/reset, watchdog expiry, ESP power loss and each failure stage; isolate heater power on bench.
- Inject Wi-Fi/HA disconnect, insufficient storage/heap, ESP restart, target reset, power failure during erase/program/verify, corrupt metadata and retry.
- Compare stock loader and journal before/after; verify no write outside approved region and successful SD fallback; preserve configuration if supported and test migration.
- Verify signed release assets and displayed version match actual running firmware. Check native update progress and both board configs; owner compiles ESPHome in HA.
- Only mark feature complete after real hardware qualification and documented recovery, not after compilation alone.

See [roadmap](ROADMAP.md) for milestones and [ESPHome update documentation](https://esphome.io/components/update/) for the framework interface. This file is a design specification only.
