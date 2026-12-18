# Dryer firmware update over Wi-Fi

**English** · [Italiano](remote-firmware-update.it.md)

Since R6 the ESP updates the dryer firmware through the UART wiring it already uses. No SWD, NRST or other extra wires are needed, and a one-way UART isolator works. The first update on a real dryer, R7 to R8 on 2026-12-17, took 8 minutes 20 seconds and kept the settings; R9 and R10 followed the same way. Power loss and damaged transfers are tested only in the emulator.

## Use

Step-by-step guide with photos: [installation.md](installation.md).

1. Install the R6 or later package once from microSD. Older firmware cannot receive updates over UART, and the microSD package remains the recovery route.
2. Install the ESPHome firmware that contains the update component. See [ESPHome setup](../esphome/README.md).
3. On the dryer, enable Settings > Experimental > UART and confirm the restart. Check that Allow remote start, on the same page, is on. A microSD installation may clear the UART setting.
4. Test the path once, supervised: press **Reinstall dryer firmware** in Home Assistant. It sends the bundled build again even when the dryer already has it. The build number cannot prove this installation; the screen must go dark for about 15 seconds.
5. For a newer build, open **Dryer firmware** and press Install. Allow about 8 minutes.

The dryer image is part of the ESPHome firmware. For a later dryer release, press Update in ESPHome Device Builder first; then the Update entity offers the new dryer build. Nothing is installed automatically and no drying cycle starts after an update.

**Where updates come from.** Home Assistant takes the dryer firmware from this repository, [MzTechnology97/elegoo-h1-ht-custom-firmware](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware): the board files load `h1ht_updater`, with `firmware.ota` inside, from the `feature/esphome-remote` branch. Each release replaces that file, so the next Install in Device Builder brings the new dryer build. The same build is also on the [Releases page](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases): the microSD package, the `.ota` image and the `.bin`, with their SHA-256.

The dryer accepts an update only while idle, with remote start allowed, a valid heater sensor and a heater at 50 °C or less, because the fan stops during installation.

## How it works

| Flash | Use |
| --- | --- |
| `0x08000000`, 32 KB | Stock microSD loader, never written |
| `0x08008000`, 2 KB | Boot block, never written by an update over UART |
| `0x08008800`, up to `0x08047000` | Application |
| `0x08047000`, 4 KB | Settings journal, never written by an update |
| `0x08048000`, 224 KB | Staging area for the compressed image |

1. The running application erases the staging area and stores the LZ4-compressed image there. The installed firmware is unchanged, so this part can fail or stop at any time.
2. On INSTALL the dryer checks the CRC-32 of the header and of the compressed data, marks the image as committed, saves its settings and restarts.
3. The boot block unpacks the image over the application, checks its CRC-32 and marks it done. Outputs stay in their reset state and the screen stays dark, for about 15 seconds.
4. If power fails during step 3, the boot block starts the unpacking again at the next power-on.

The raw application does not fit twice in flash, so there is no automatic return to the previous version. If a correctly installed but faulty release does not start, restore the dryer from microSD.

### Image

`make release` writes `esphome/components/h1ht_updater/firmware.ota`: ten little-endian 32-bit words (magic with board and format, packed bytes, packed CRC, image bytes, image CRC, build, header CRC, commit, started, done), then one LZ4 block. The last three words are `0xFFFFFFFF` in the file; the dryer programs them. The build number is the release number, R14 = 14. Raise it in `firmware/version.hpp` for every release.

### Protocol

| Line | Meaning |
| --- | --- |
| `@<id>,UPDATE,<total bytes>*<CRC16>` | Open a session and erase the staging area |
| `#<offset>,<base64 of up to 192 bytes>*<CRC16>` | One block |
| `@<id>,INSTALL,0*<CRC16>` | Check, commit and restart |
| `%<status>,<next offset>*<CRC16>` | Dryer reply: 0 receiving, 1 installing, 2 image rejected |

A refused UPDATE is acknowledged in telemetry with the usual `ack_code`. Telemetry pauses during a session. The reply always names the next wanted offset, so lost, damaged and repeated blocks correct themselves. A session ends after 10 seconds of silence or on STOP. Telemetry reports the installed build as `fw_build`.

### Trust

The image is not signed. It reaches the dryer only inside the ESPHome firmware, which is protected by the ESPHome OTA password and the encrypted API, and compiled from this repository. CRCs detect damage, not tampering: anyone who can flash the ESP or reach the UART wires can install dryer firmware. Keep both off untrusted networks.

### Why not SWD

The earlier design used the ESP as an SWD programmer. It needs an NRST wire, a bidirectional isolator, and halts the controller while its outputs may be active. The UART path avoids all three. SWD remains the way to repair the loader or boot block.

## Verification

Passed in software:

- Boot block: installation, resume after five power cuts, damaged, uncommitted and blank images.
- Dryer side: refusal without permission, with a hot heater, or with a wrong size; abandoned session; STOP; damaged, repeated and early blocks; complete transfer and installation.
- The real ESPHome component against the emulated dryer firmware, including lost replies, up to the new build reported in telemetry.

Done on a real dryer: the first microSD installation, start through the boot block, and complete updates under real Wi-Fi load with the D1 Mini software UART (R7 to R10), with settings kept.

Still required on hardware:

- [ ] The stock microSD loader still working after a Wi-Fi update.
- [ ] Power cuts during transfer and during installation.
- [ ] Heater, fan and motor outputs while the boot block runs.
- [ ] Recovery from microSD after a Wi-Fi update.
