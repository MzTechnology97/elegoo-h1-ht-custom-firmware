# H1 HT remote control (experimental)

Fork of Beta 0.21 (R10) for SPA001-MB V1.2. The GD32 remains responsible for heating, sensors, fans, vents, motor, watchdog and safety. ESPHome is only a network/serial gateway. No cloud or MQTT is required. This is development firmware, not a safety-certified product. Physical tests are required before routine use. Never operate an experimental heater unattended.

## Wiring

Unplug the dryer before opening it. Follow the upstream [UART wiring notes](../docs/uart-experiment.md). Use a galvanically isolated 3.3 V TTL UART interface, correctly powered on both sides; do not assume the mainboard ground is isolated from mains. Leave RST and unused header pins disconnected. Do not feed the ESP from the board's 3.3 V rail without verifying its capacity. Disconnect the UART before using SWD. Mount electronics away from heat and mains wiring.

| Dryer debug header | Isolated UART | ESP32-C3 example |
|---|---|---|
| CLK (PA14, TX) | dryer TX -> ESP RX | GPIO5 |
| DIO (PA13, RX) | ESP TX -> dryer RX | GPIO4 |
| GND | dryer-side GND | ESP-side GND (separate across isolation) |

9600 baud, 8N1. Power the ESP from a suitably rated separate isolated supply. Alternatively a D1 Mini can take 3.3 V from the header and stay fully enclosed, without an isolator and **never with USB connected**; the rail capacity is not measured yet. Wiring and checks are in [procedura-flash-remoto.md](../docs/procedura-flash-remoto.md) (Italian).

For the D1 Mini, GPIO5 is marked D1 (RX) and GPIO4 is marked D2 (TX). The ESP8266 uses a software UART on these pins; verify reception and CRC/ack reliability under Wi-Fi load during physical testing. Both board configurations use 3.3 V TTL levels. Do not connect USB while directly connected to or powered by the dryer unless electrical isolation and backfeed protection have been verified.

## Setup

1. Confirm the board revision and follow upstream installation instructions (stock v1.2.5 before first custom firmware). Build this branch using `make package` from firmware/ (output: build/ELEGOO_H1_HT_Beta_0.21_Remote-R6.zip). Do not install an upstream release if remote commands are required.
2. On dryer enable Settings > Experimental > UART and restart. This repurposes SWD pins.
3. Copy either `elegoo-h1-ht.yaml` (ESP32-C3) or `elegoo-h1-ht-d1-mini.yaml` (Wemos D1 Mini / ESP8266) into the ESPHome configuration directory. It loads the shared configuration, the updater and the dryer firmware from GitHub. Choose only one configuration per dryer; both use the same default device name. Check board type and pins. Set `wifi_ssid`, `wifi_password`, `dryer_api_key` (unique 32-byte base64 key, e.g. openssl rand -base64 32) and `dryer_ota_password` in your private secrets.yaml. Never commit secrets.

   **Local files:** to use a local copy instead, put `h1ht-common.yaml` and `components/` beside the board file and replace its `packages` and `external_components` sections:

   ```yaml
   packages:
     h1ht: !include h1ht-common.yaml
   external_components:
     - source: {type: local, path: components}
   ```
4. Validate and install ESPHome via USB. Add the discovered ESPHome device in Home Assistant.
5. Check live telemetry first. Enable UART under Settings > Experimental. Allow remote start, on the same page, is on by default since R7 and is stored on the dryer. START and RESUME need valid sensors, a closed lid, no self-test and no unacknowledged fault. The filament reminder is not shown for a remote start: secure the spool first.

Home Assistant exposes temperature, humidity, actual fan speed/duty, heating state, lid, vents, remaining time, fault code, UART online, start readiness, and last command result. Controls include start/pause/resume/stop, target temperature (45–100 C in 5 C steps), duration (30–5760 minutes in 30-minute steps), humidity (0 = timed mode), humidity hold (30-minute increments), profile index and rotation mode. Profile IDs 0–11 are built-in in upstream order (PLA, PETG, TPU, ABS, ASA, PET, PP, PC, PA, PAHT-CF, PVA 80, PVA 45); 12 is custom (read-only index; choose custom via parameter edits); 13–20 are saved slots. An empty profile or inconsistent hold is rejected. Parameters are editable while idle, finished or manually paused. R2 adds manual fan duty (0-100%, only idle or normal pause; requires a closed lid for nonzero duty), rotation speed (50-200%, in 25% steps), and number of one-minute rotation runs (1-5). The material selector shows built-in material names and numbered saved slots; custom profile creation/naming remains on the dryer. The ESP reports the actual readback rather than assuming a command worked.

If the UART is lost, the ESP marks the connection offline after 3.5 s, invalidates numeric telemetry and stops sending commands; some last-known binary/control states may remain displayed. A command timeout is an unknown outcome, not proof of failure; no automatic retry. Wi-Fi/ESP failure does not alter an autonomous dryer cycle. Always have access to local stop/power controls. Remote commands do not acknowledge safety faults or bypass hardware interlocks. Restrict HA/ESPHome to a trusted LAN; do not forward its ports to the Internet.

## Protocol

Commands are ASCII `@<id>,<verb>,<unsigned argument>*<CRC16>\n`. ID must be nonzero; CRC16-CCITT-FALSE (poly 0x1021, init 0xffff, no reflection or XOR-out), 4 uppercase hex digits over the body after @ and before *. Lifecycle verbs START, PAUSE, RESUME, STOP require argument 0. TEMP (C), TIME (minutes), RH (%), HOLD (minutes), PROFILE (index), ROTATION (0 off, 1 interval, 2 continuous). Protocol 2 adds FAN (percent), ROT_SPEED (percent), ROT_RUNS (count) and PROGRAM (packed atomic program). Invalid or damaged frames are dropped. One outstanding command except STOP, which replaces an unprocessed command and can supersede an ESP command awaiting confirmation. A superseded command may already have executed. The last completed ID is deduplicated; no persistent replay protection. CRC is corruption detection, not authentication.

Telemetry retains the upstream comma-separated key:value format and adds remaining_s, duration_s, rh_target, hold_min, profile, rotation, notice, remote_start, ack_id, ack_code. A CRC suffix *XXXX covers the CSV before the suffix. This fork requires CRC telemetry for ESPHome; upstream unmodified telemetry is not accepted. The last ack is repeated in telemetry: 0 none, 1 accepted, 2 busy, 3 range, 4 safety interlock, 5 local confirmation, 6 failed. Valid telemetry normally arrives once per second; a failed UART transmission is discarded by the ESP. Commands go through the existing application cycle methods and never directly actuate the heater.

## Protocol 2/3 / additional Home Assistant features

R2 appends `proto:2,armed,fan_set,rot_speed,rot_runs,rx_bad,rx_drop,rx_over,tx_abort` to the existing telemetry. Diagnostic counters are since GD32 boot; rx_bad counts rejected command lines, rx_drop counts duplicate/busy/replaced commands, rx_over counts receive overflow batches, tx_abort counts interrupted transmissions. ESP counts rejected telemetry frames separately. R1 telemetry remains readable, but the new gateway disables remote START/RESUME and R2-only commands until protocol 2 or 3 is detected. No automatic retries.

The PROGRAM argument is an unsigned bitfield: bits 0-3 = (temperature-45)/5; bits 4-11 = minutes/30; bits 12-18 = RH; bits 19-26 = hold_minutes/30; bits 27-31 must be zero. All ranges and consistency checks are applied by the dryer before changing the program. The HA native API action `esphome.elegoo_h1_ht_set_drying_program` accepts integer temperature, minutes, humidity, hold_minutes. Example: 65, 480, 20, 60. This configures but does not start a cycle.

The ESPHome board configs share h1ht-common.yaml. Dew point and absolute humidity are calculated from valid chamber temperature and RH; these describe the air, not the moisture content of the spool. Estimated heater power and energy use the actual heater state and the reported heater-on millisecond counter. Set the "Nominal heater power for estimate" entity to a verified wattage (default 0 = unavailable). Energy is accumulated in RAM from valid consecutive telemetry, skips long gaps and resets the baseline on dryer reboot; it resets on ESP reboot, excludes electronics/fan/motor and is not metered energy. The PTC's actual power varies with temperature. There are also time-at-target, Wi-Fi RSSI, uptime, protocol version and UART diagnostics.

The dryer retains autonomous safety. STOP is prioritized without acknowledging thermal/sensor faults; during a latched fault it inhibits heating and reports a safety interlock, and a lid-only pause is cancelled to prevent automatic lid resume. No network reconnect initiates a cycle. Editing named profiles over UART, persistent energy history and adaptive drying are not implemented in R2.

## R7 protocol additions

| Verb | Argument |
| --- | --- |
| `NONSTOP`, `PRECISION` | 0 or 1, only while idle |
| `VENTS` (R10) | 1 opens the vents at intervals while drying, 0 keeps them open; telemetry reports `vents` |
| `MAINTAIN` | 0 = temperature for the material, or 45–100 in steps of 5. Replaces the current cycle |
| `STORAGE` | 0 = off, or 5–60 %RH in steps of 5 |

`TEMP` and `PROGRAM` accept up to 100 °C and `ROT_SPEED` up to 200. Telemetry gains `mode` (0 timed, 1 non-stop, 2 print maintenance, 3 smart storage run), `precise` and `storage`. With older firmware the gateway refuses the new verbs.

Every 5 seconds the ESP also sends `$<ip>,<rssi>,<ha>,<network>*<CRC16>`: the IPv4 address as one decimal number, the signal as positive −dBm (0 = no Wi-Fi), 1 when Home Assistant is connected, and the network name. The dryer sends no reply and discards the data after 15 seconds. Behavior: [Home Assistant integration](../docs/home-assistant.md#r7-no-remote-limits-print-maintenance-and-smart-storage).

## R3: rotation and interrupted cycle recovery

Spool rotation is off on factory defaults, migration from previous firmware settings, STOP and normal completion. Enable it explicitly on the touchscreen or via the "Spool rotation enabled" switch; the switch restores the last selected interval/continuous mode. The selection, speed and interval settings are saved separately from the active mode. Changing material alone does not turn on the motor. The switch and existing selector use the actual dryer readback. Rotation can be disabled or enabled during drying subject to the lid and spool-safety checks (speed and interval parameters are still editable only while idle or manually paused). Existing profiles store material programs; rotation preferences are currently global, not separate settings inside each saved material profile.

Protocol 3 uses the same telemetry fields as protocol 2, with `proto:3`. ROTATION 3 restores the last enabled mode; 0 switches off, 1 selects interval, 2 selects continuous. The gateway also understands protocol 2; on that version the switch enables interval.

After a genuine power-on reset, an interrupted timed drying cycle resumes the saved program and remaining time even if idle startup is Off or a different startup preset was selected. The existing ten-second countdown and interlocks remain. The saved checkpoint (normally every 30 seconds) is the recovery point; time without power is not counted. Manual pause, faults, non-stop mode, watchdog/software reset, or invalid/unsafe startup conditions are not treated as a normal automatic recovery. For standard automatic recovery lid detection must remain enabled, valid sensor readings are required and the lid must be closed. An explicitly configured idle startup program retains its original behavior; leave idle startup Off if you only want interrupted cycles to resume.

R6 updates the dryer firmware over the same UART. See [GD32 firmware update over Wi-Fi](../docs/remote-firmware-update.md).

### R3: Display economy

DISPLAY 0 restores the configured screen timeout; DISPLAY 1 enables persistent backlight economy. Readback: disp_econ (policy), backlight (commanded actual LED state). Both fields are required for capability detection. The first touch wakes without activating a control, then 30 seconds of inactivity returns to dark. Existing fault, lid, boot and diagnostic overrides remain. This is not complete LCD power-off and no 3.3 V current saving has been measured. Economy is disabled by default; enable once and the setting persists through normal power cycles.

## Validation

Run `make test package` from firmware/ (requires LVGL 8.3.11 and ARM GCC). Run hardware_test.py with Unicorn 2.1.4 and the matching ARM nm. Validate either board configuration with `esphome config` and private test secrets. Run `python3 esphome/gateway_test.py firmware/build/h1ht-beta-0.21.bin` on Linux to drive the dryer firmware in Unicorn from the real gateway configuration, over a half-duplex serial link like the one on the D1 Mini. The owner compiles and installs the ESPHome build using Home Assistant Device Builder. R3 passed clean ARM build, unit tests, full Unicorn hardware emulation and a dedicated display-economy fault/backlight test; both board YAML configurations passed validation. R6 passed the same build, unit, UI and emulation tests; both board files validated with ESPHome 2026.8.2 and 2026.12.1, and the update component installed R6 on the emulated dryer. Firmware and ESPHome must still be physically validated together: UART wiring, malformed frames, start rejection, local/remote synchronization, stop, disconnect and sensor fault behavior. No experimental build should be considered suitable for unattended operation.
