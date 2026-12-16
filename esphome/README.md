# H1 HT remote control (experimental)

Fork of Beta 0.21 (R2) for SPA001-MB V1.2. The GD32 remains responsible for heating, sensors, fans, vents, motor, watchdog and safety. ESPHome is only a network/serial gateway. No cloud or MQTT is required. This is development firmware, not a safety-certified product. Physical tests are required before routine use. Never operate an experimental heater unattended.

## Wiring

Unplug the dryer before opening it. Follow the upstream [UART wiring notes](../docs/uart-experiment.md). Use a galvanically isolated 3.3 V TTL UART interface, correctly powered on both sides; do not assume the mainboard ground is isolated from mains. Leave RST and unused header pins disconnected. Do not feed the ESP from the board's 3.3 V rail without verifying its capacity. Disconnect the UART before using SWD. Mount electronics away from heat and mains wiring.

| Dryer debug header | Isolated UART | ESP32-C3 example |
|---|---|---|
| CLK (PA14, TX) | dryer TX -> ESP RX | GPIO5 |
| DIO (PA13, RX) | ESP TX -> dryer RX | GPIO4 |
| GND | dryer-side GND | ESP-side GND (separate across isolation) |

9600 baud, 8N1. Power the ESP from a suitably rated separate isolated supply.

For the D1 Mini, GPIO5 is marked D1 (RX) and GPIO4 is marked D2 (TX). The ESP8266 uses a software UART on these pins; verify reception and CRC/ack reliability under Wi-Fi load during physical testing. Both board configurations use 3.3 V TTL levels. Do not connect USB while directly connected to or powered by the dryer unless electrical isolation and backfeed protection have been verified.

## Setup

1. Confirm the board revision and follow upstream installation instructions (stock v1.2.5 before first custom firmware). Build this branch using `make package` from firmware/ (output: build/ELEGOO_H1_HT_Beta_0.21_Remote-R2.zip). Do not install an upstream release if remote commands are required.
2. On dryer enable Settings > Experimental > UART and restart. This repurposes SWD pins.
3. Copy either `elegoo-h1-ht.yaml` (ESP32-C3) or `elegoo-h1-ht-d1-mini.yaml` (Wemos D1 Mini / ESP8266), together with `h1ht-common.yaml` and `h1ht_protocol.h`, into the ESPHome configuration directory. Choose only one configuration per dryer; both use the same default device name. Check board type and pins. Set `wifi_ssid`, `wifi_password`, `dryer_api_key` (unique 32-byte base64 key, e.g. openssl rand -base64 32) and `dryer_ota_password` in your private secrets.yaml. Never commit secrets.
4. Validate and install ESPHome via USB. Add the discovered ESPHome device in Home Assistant.
5. Check live telemetry first. Keep lid detection and standard temperature limits enabled. For remote START/RESUME the dryer must be on Home, have valid sensors, a closed lid, no fault, no self-test, and no experimental high-temperature, precision heat, high speed or non-stop mode. On the dryer open Settings > Experimental, enable Allow remote start, then return to Home. This permission is RAM-only, off after reboot, fault or remote STOP. It cannot be enabled by UART. The local filament reminder must also be disabled explicitly after verifying the spool is secured. A remote start cannot bypass it. START works only from idle; RESUME only from a normal manual pause. A recovery or fault requires local interaction.

Home Assistant exposes temperature, humidity, actual fan speed/duty, heating state, lid, vents, remaining time, fault code, UART online, start readiness, and last command result. Controls include start/pause/resume/stop, target temperature (45–85 C in 5 C steps), duration (30–5760 minutes in 30-minute steps), humidity (0 = timed mode), humidity hold (30-minute increments), profile index and rotation mode. Profile IDs 0–11 are built-in in upstream order (PLA, PETG, TPU, ABS, ASA, PET, PP, PC, PA, PAHT-CF, PVA 80, PVA 45); 12 is custom (read-only index; choose custom via parameter edits); 13–20 are saved slots. An empty profile or inconsistent hold is rejected. Parameters are editable only while idle or manually paused, on Home. R2 adds manual fan duty (0-100%, only idle or normal pause; requires valid sensors and closed lid for nonzero duty), rotation speed (50-100%, in 25% steps), and number of one-minute rotation runs (1-5). The material selector shows built-in material names and numbered saved slots; custom profile creation/naming remains on the dryer. The ESP reports the actual readback rather than assuming a command worked.

If the UART is lost, the ESP marks the connection offline after 3.5 s, invalidates numeric telemetry and stops sending commands; some last-known binary/control states may remain displayed. A command timeout is an unknown outcome, not proof of failure; no automatic retry. Wi-Fi/ESP failure does not alter an autonomous dryer cycle. Always have access to local stop/power controls. Remote commands do not acknowledge safety faults or bypass hardware interlocks. Restrict HA/ESPHome to a trusted LAN; do not forward its ports to the Internet.

## Protocol

Commands are ASCII `@<id>,<verb>,<unsigned argument>*<CRC16>\n`. ID must be nonzero; CRC16-CCITT-FALSE (poly 0x1021, init 0xffff, no reflection or XOR-out), 4 uppercase hex digits over the body after @ and before *. Lifecycle verbs START, PAUSE, RESUME, STOP require argument 0. TEMP (C), TIME (minutes), RH (%), HOLD (minutes), PROFILE (index), ROTATION (0 off, 1 interval, 2 continuous). Protocol 2 adds FAN (percent), ROT_SPEED (percent), ROT_RUNS (count) and PROGRAM (packed atomic program). Invalid or damaged frames are dropped. One outstanding command except STOP, which replaces an unprocessed command and can supersede an ESP command awaiting confirmation. A superseded command may already have executed. The last completed ID is deduplicated; no persistent replay protection. CRC is corruption detection, not authentication.

Telemetry retains the upstream comma-separated key:value format and adds remaining_s, duration_s, rh_target, hold_min, profile, rotation, notice, remote_start, ack_id, ack_code. A CRC suffix *XXXX covers the CSV before the suffix. This fork requires CRC telemetry for ESPHome; upstream unmodified telemetry is not accepted. The last ack is repeated in telemetry: 0 none, 1 accepted, 2 busy, 3 range, 4 safety interlock, 5 local confirmation, 6 failed. Valid telemetry normally arrives once per second; a failed UART transmission is discarded by the ESP. Commands go through the existing application cycle methods and never directly actuate the heater.

## Protocol 2 / additional Home Assistant features

R2 appends `proto:2,armed,fan_set,rot_speed,rot_runs,rx_bad,rx_drop,rx_over,tx_abort` to the existing telemetry. Diagnostic counters are since GD32 boot; rx_bad counts rejected command lines, rx_drop counts duplicate/busy/replaced commands, rx_over counts receive overflow batches, tx_abort counts interrupted transmissions. ESP counts rejected telemetry frames separately. R1 telemetry remains readable, but the new gateway disables remote START/RESUME and R2-only commands until protocol 2 is detected. No automatic retries.

The PROGRAM argument is an unsigned bitfield: bits 0-3 = (temperature-45)/5; bits 4-11 = minutes/30; bits 12-18 = RH; bits 19-26 = hold_minutes/30; bits 27-31 must be zero. All ranges and consistency checks are applied by the dryer before changing the program. The HA native API action `esphome.elegoo_h1_ht_set_drying_program` accepts integer temperature, minutes, humidity, hold_minutes. Example: 65, 480, 20, 60. This configures but does not start a cycle.

The ESPHome board configs share h1ht-common.yaml locally. Dew point and absolute humidity are calculated from valid chamber temperature and RH; these describe the air, not the moisture content of the spool. Estimated heater power and energy use the actual heater state and the reported heater-on millisecond counter. Set the "Nominal heater power for estimate" entity to a verified wattage (default 0 = unavailable). Energy is accumulated in RAM from valid consecutive telemetry, skips long gaps and resets the baseline on dryer reboot; it resets on ESP reboot, excludes electronics/fan/motor and is not metered energy. The PTC's actual power varies with temperature. There are also time-at-target, Wi-Fi RSSI, uptime, protocol version and UART diagnostics.

The dryer retains autonomous safety. STOP is prioritized without acknowledging thermal/sensor faults; during a latched fault it inhibits heating and reports a safety interlock, and a lid-only pause is cancelled to prevent automatic lid resume. No network reconnect initiates a cycle. Climate, editing named profiles over UART, persistent energy history and adaptive drying are not implemented in R2.

## Validation

Run `make test package` from firmware/ (requires LVGL 8.3.11 and ARM GCC). Run hardware_test.py with Unicorn 2.1.4 and the matching ARM nm. Run `esphome config elegoo-h1-ht.yaml` then `esphome compile elegoo-h1-ht.yaml` with private test secrets. Firmware and ESPHome must still be physically validated together: UART wiring, malformed frames, start rejection, local/remote synchronization, stop, disconnect and sensor fault behavior. No experimental build should be considered suitable for unattended operation.
