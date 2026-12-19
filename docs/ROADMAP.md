# MzTechnology97 fork — development roadmap

**English** · [Italiano](ROADMAP.it.md)

Status: 2026-12-18. Target: ELEGOO H1 HT, SPA001-MB V1.2, GD32F303VET6; ESP8266 Wemos D1 Mini preferred for the first installation, ESP32-C3 also supported. This is an experimental fork, not a safety-certified product.

## Status and source of truth

- **Published:** code committed to `feature/esphome-remote`, the only branch of this fork; not a stable appliance release.
- **WIP:** local changes or partial implementation; not ready to install.
- **Planned:** specification only.
- **Validated:** distinguish unit tests, emulator, YAML validation, build and real hardware tests. First physical results: [trials on a real dryer](installation.md#first-trial-on-a-real-dryer). The updater took a real dryer from R7 to R10 over Wi-Fi.
- Upstream Beta 0.21 is the base. Keep upstream attribution and MIT license. Do not confuse upstream releases with fork builds.

## Milestones

| Revision | Scope | Status |
| --- | --- | --- |
| R1 | CRC UART telemetry/control, ESPHome native API, ESP32-C3 and D1 Mini | Published: e07114b, 81861b5 |
| R2 | Protocol 2, stop priority, local permission, atomic programs, fan/rotation parameters, humidity/energy/diagnostics, common YAML | Published: 1ed8c3a |
| R3 | Persistent permission, rotation off by default, independent switch, interrupted cycle recovery, display economy | Published; clean build, unit and emulator tests passed; physical validation pending |
| R4 | Climate, named profile management, black box, diagnostics/energy refinements | Climate implemented, software tests passed; rest planned |
| R5 | Adaptive drying, scheduling and notifications | Planned |
| R6 | GD32 firmware update over the existing UART, Home Assistant Update entity | Implemented; emulator and end-to-end software tests passed; physical validation pending |
| R7 | No remote limits, print maintenance, smart storage, Wi-Fi status on the display | Implemented; software tests passed; first physical trial done, qualification pending |
| R8 | Temperature and duration changes during a cycle, temperature unlock kept after a restart | Installed on a real dryer; the new functions still need a physical trial |
| R9 | Fixed fan speed during a cycle | Works on a real dryer: about 7000 rpm at 100%, chamber about 67 °C with a 90 °C target |
| R10 | Vents at intervals while drying | Works on a real dryer: chamber only about 0.6 °C warmer; effect on drying not measured |
| R11 | About page credits the original author and this fork; documentation in English and Italian | Software tests passed; installed on the dryer over Wi-Fi through the D1 Mini on 2026-12-18 (about 8 minutes, settings kept) |
| R12 | 13 more built-in materials: PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF; dryer modes as presets of the Dryer card; duplicate entities removed | Software tests passed; installed on the dryer over Wi-Fi through the D1 Mini on 2026-12-18 (about 8 minutes, settings kept) |
| R13 | Smart storage by material: each material's own humidity level, time and temperature; Home Assistant select with Off, By material and fixed levels | Software tests passed; installed on the dryer over Wi-Fi through the D1 Mini on 2026-12-18 (about 11 minutes, settings kept); By material turned on, no automatic run seen yet |
| R14 | Humidity end by material: each built-in preset stops after at least 4 hours at its humidity level, otherwise after 8 hours; the level shows on the preset cards. Home Assistant: dryer card for the Home Assistant Marketplace (HACS) and connected printer package | Software tests passed; published as a GitHub release; installed on the dryer over Wi-Fi through the D1 Mini on 2026-12-18 (about 8 minutes, settings kept); a cycle that stops at its humidity level not seen yet |
| Card 1.2.1 | Home Assistant dryer card: animated vector dryer (the spool turns with rotation on, orange accents while heating), status, buttons for the current phase, program, connected printer, dryer update; installed from the Home Assistant Marketplace (HACS), with a one-click My Home Assistant button in the README and the card guide | Released as [card-1.2.1](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases/tag/card-1.2.1); installed from the Marketplace on 2026-12-18; animations seen on a real dryer during a drying cycle with continuous rotation; the button opens the card's Marketplace page on a real Home Assistant |
| R15 | Fixes from the [R14 review](REVIEW-2026-12-18.it.md): a long serial line left over from an ended update can no longer overrun the message history; turning on Smart storage from Home Assistant needs Allow remote start, like a remote start (turning it off is always allowed); full check of the update file before the D1 build; stricter telemetry checks in the gateway | Software tests passed (ARM build, unit, touchscreen, emulator, gateway, ESPHome); published as a GitHub release; installed on the dryer over Wi-Fi through the D1 Mini on 2026-12-19 (about 8 minutes, settings kept); the Smart storage consent not yet tried on the dryer |
| R16 | PrintBuddy integration and optional advanced workflows | Planned |

Numbers are proposed milestones, not release dates. Dependencies and hardware test gates take precedence.

## R1 — baseline (published)

- [x] Bidirectional UART on PA13/PA14, 9600 8N1; CRC16 framing, IDs, acknowledgements, timeout, last-ID deduplication.
- [x] Start, pause, resume, stop; target temperature, duration, RH target/hold, profile index, rotation mode.
- [x] Actual temperatures, humidity, fan, heater, lid, vent states/faults, phase and remaining time.
- [x] ESPHome native encrypted API, Wi-Fi, ESP OTA; ESP32-C3 and D1 Mini board configs.
- [x] ARM and initial ESP builds, parser and emulator tests reported successful at R1.
- [ ] Physical UART, power, isolation, Wi-Fi load and safety validation.

## R2 — robustness and telemetry (published)

- [x] STOP priority; no remote clearing of thermal faults.
- [x] Local touchscreen authorization for remote start (R2 RAM-only).
- [x] Protocol 2 detection; atomic PROGRAM native API action; non-optimistic state readback.
- [x] Fan manual duty only idle/normal pause; rotation speed and runs; material names and numbered saved slots.
- [x] UART invalid/drop/overflow/TX abort counters; ESP invalid telemetry count, RSSI and uptime.
- [x] Dew point, absolute humidity, time at target; nominal PTC power and RAM-only energy estimate.
- [x] Common local YAML shared by both boards.
- [x] ARM build, unit/emulator tests, both YAML configs validated. ESP compilation deliberately left to Home Assistant for R2 and later.
- [ ] Validate actual sensor readings, interlocks and synchronization on a real appliance.

## R3 — user-requested behavior (published, experimental)

- [x] Implemented: journal-backed remote start permission survives ESP/GD32 reboot, outage, STOP and fault; safety gate remains independent.
- [x] Implemented: rotation defaults off, including old configuration migration; separate HA switch, remember interval/continuous preference, OFF on STOP/normal completion.
- [x] Implemented: actual power-on reset resumes saved interrupted timed cycle even with idle startup Off or another startup preset; no counting unpowered time; retain countdown and safe sensor/lid checks.
- [x] Implemented: protocol 3 and gateway compatibility with protocol 2; unit tests and YAML config validation.
- [x] Clean ARM rebuild in a separate build directory fixed the previous emulator regressions; full hardware emulation suite passed, including profile save and manual fan.
- [ ] Verify on-device checkpoint persistence, power cuts, reset causes, manual pause/fault/non-stop exclusion, idle behavior and live rotation.
- [ ] Per-material rotation preferences (optional, separate from explicit enable); current implementation stores global mode/speed/runs, not individual profile rotation.
- [x] Unit tests verify stopped cycles with idle startup Off are not automatically restarted. Preserve the upstream separate idle-start setting; leave it Off for recovery-only behavior.
- [ ] Physical power-cut validation after STOP and completion.

### Display economy (R3 published)

- [x] Implemented: journal-persisted backlight economy mode, off by default; Settings > Screen timeout and HA switch Display economy.
- [x] Implemented: DISPLAY 0/1 and CRC telemetry disp_econ/backlight, capability detection, actual state readback; applies to D1 Mini and ESP32-C3.
- [x] Implemented: touch wakes screen for 30 seconds; first touch is consumed; boot, countdown, lid/fault, storage errors and diagnostics retain existing keep-awake priority.
- [x] Clean ARM build, host tests (persistence, touch/alert override, parser), full emulator suite and both YAML configs validated. Additional PD13 emulator test passed for economy mode: sleep, fault wake, acknowledgement and 30-second inactivity.
- [ ] Verify on actual board that backlight is on the 3.3 V rail and measure regulator current/temperature and transient voltage under Wi-Fi load. Do not assume disabling backlight provides sufficient current headroom.
- [ ] Optional later optimization: validate controller-specific LCD sleep/wake and redraw, avoid unnecessary rendering while asleep without delaying safety loop. Current implementation disables LED backlight only; LCD logic/touch remain powered.

## R4 — richer Home Assistant and diagnostics (in progress)

- [x] Native Climate entity (ESPHome only, no new dryer firmware needed; driven against the emulated dryer) representing dryer setpoint, actual temperature and activity; no independent heating loop, no implicit start from setpoint change, explicit guarded start/stop.
- [ ] List/create/edit/delete named profiles over UART; stable slot IDs, bounded names, atomic updates, validated ranges, no editing active cycle unexpectedly. Optional per-material rotation preferences must never bypass global enable.
- [ ] Firmware black box: bounded event ring, sequence/uptime/reset reason, fault snapshots, remote command outcomes, cycle start/end/recovery, deduplication. Reuse existing fault journal; budget flash endurance. Read paginated events via ESPHome.
- [ ] Runtime counters: heater, fan, spool motor, vents; reset/recovery counts; expose diagnostics and fault notifications in HA.
- [ ] Improve energy estimate persistence and reset handling; distinguish estimate from measured power, optional external power meter.
- [ ] Improve stale entity handling and protocol capabilities/version reporting; robust command IDs across reconnects, explicit acknowledgement semantics.

## R5 — drying modes (planned)

- [ ] Adaptive drying: use RH/absolute humidity/dew-point trends and temperature qualification, minimum and maximum material-specific exposure, sensor validity, ventilation state; air readings are not direct spool moisture measurement.
- [x] Maintenance mode: implemented in R7 as print maintenance and smart storage.
- [ ] HA notifications and scheduled/preheat workflows with local authorization; no start on mere reconnection. Validate separately before enabling unattended automation.

## R6 — GD32 update over Wi-Fi (implemented, experimental)

See [remote update](remote-firmware-update.md) and [Home Assistant integration](home-assistant.md). The update uses the existing UART wires instead of SWD and NRST; the reasons are in the first document.

- [x] R6.1 permanent 2 KB boot block: unpacks a committed image, resumes after power loss, never rewritten over UART. Loader and journal are outside every write range.
- [x] R6.2 image: LZ4, board and format magic, build number, CRC-32; `make release` places it in the ESPHome component. No signature, because the image travels only inside the ESPHome firmware.
- [x] R6.3 dryer receiver: idle on Home, local permission, valid sensor and heater at 50 °C or less; timeout and STOP.
- [x] R6.4 ESPHome component `h1ht_updater` with a separate Update entity, progress, manual install, blocked reason and result.
- [x] R6.5 fault injection in emulation: power cuts while unpacking, corrupt and incomplete images, lost and damaged blocks, abandoned transfer.
- [x] Board YAML files load the shared configuration from GitHub, so Home Assistant needs one file. They no longer fail to compile on current ESPHome versions (the local `rh` value hid the `rh` sensor).
- [x] UI tests adapted to the R3 rotation defaults; they had failed since R3.
- [x] **Reinstall dryer firmware** button, to test or repair the update path without a newer build.
- [ ] R6.6 supervised hardware qualification: see the list in the update document. Never auto-install or auto-start heat after update.

## R7 — full remote control and storage (implemented, experimental)

Behavior: [Home Assistant integration](home-assistant.md#functions).

- [x] Every display function available remotely, up to 100 °C; physical protections and local fault acknowledgement kept.
- [x] Print maintenance by material, until stopped.
- [x] Smart storage: automatic bounded runs when chamber humidity rises.
- [x] Display pages for both, Wi-Fi icon and Wi-Fi module page.
- [x] Unit, display and emulator tests; real ESPHome configuration driven against the emulated dryer.
- [x] First trial on the appliance: microSD installation, telemetry, remote start, Wi-Fi page and the first minutes at 85 °C.
- [ ] Supervised trials on the appliance: above 85 °C, long maintenance, storage thresholds and real humidity readings.

## R16 — PrintBuddy (planned)

- [ ] Expose stable dryer state to PrintBuddy, map materials and readiness, notifications, user-approved programs.
- [ ] Optional local integration/API; keep GD32 safety autonomous and avoid creating a second source of truth for control.
- [ ] Consider upstream contributions where appropriate.

## Development and release rules

Build GD32 on the Windows development PC/WSL, run `make test package`, run Unicorn hardware tests with matching ELF/nm, and validate both ESPHome YAML configurations. The owner compiles/flashes ESPHome from Home Assistant Device Builder; do not generate ESP binaries unless explicitly requested. Use dummy secrets only for validation; never commit Wi-Fi/API/OTA secrets or signing keys. Publish changes on the feature branch until reviewed. A passing build is not hardware qualification. No flash or appliance operation as part of documentation updates.
