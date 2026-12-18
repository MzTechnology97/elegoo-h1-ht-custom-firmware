# ESPHome gateway and serial protocol

**English** · [Italiano](README.it.md)

Firmware revision R15, for the SPA001-MB V1.2 board. The dryer board (GD32) stays in charge of heating, sensors, fans, vents, motor, watchdog and safety. ESPHome is only a network-to-serial gateway: no cloud or MQTT is needed. This is development firmware, not a safety-certified product. Never leave an experimental heater unattended.

Step-by-step installation with photos: [installation.md](../docs/installation.md). What Home Assistant shows and does: [home-assistant.md](../docs/home-assistant.md).

## Files

| File | Use |
| --- | --- |
| [elegoo-h1-ht-d1-mini.yaml](elegoo-h1-ht-d1-mini.yaml) | Wemos D1 Mini (ESP8266). The board used on the real dryer |
| [elegoo-h1-ht.yaml](elegoo-h1-ht.yaml) | ESP32-C3 |
| [h1ht-common.yaml](h1ht-common.yaml) | Everything shared: entities, parser, commands |
| [components/h1ht_updater](components/h1ht_updater) | Update entity that sends the dryer firmware over the UART |
| [gateway_test.py](gateway_test.py) | Drives the emulated dryer from the real configuration |

The board files load `h1ht-common.yaml` and the updater from this repository on GitHub (branch `feature/esphome-remote`), so Home Assistant needs only one file. Use one board file per dryer: both use the same device name.

## Wiring

| Dryer debug header | Direction | D1 Mini | ESP32-C3 |
| --- | --- | --- | --- |
| CLK (PA14, dryer TX) | dryer → ESP | D1 (GPIO5) | GPIO5 |
| DIO (PA13, dryer RX) | ESP → dryer | D2 (GPIO4) | GPIO4 |
| GND | | G | GND |
| 3V3 | | 3V3 (D1 Mini only, see below) | |

9600 baud, 8N1, 3.3 V levels. Leave RST and the second GND free.

- **D1 Mini inside the dryer:** it can take 3.3 V from the header and stay enclosed, without an isolator and **never with USB connected**. The rail's capacity is not measured yet. Add 1 kΩ resistors on the data lines and a 470 µF + 100 nF capacitor on the supply: see the [installation guide](../docs/installation.md#step-2-wiring-the-d1-mini).
- **Any other setup:** use a galvanically isolated 3.3 V TTL UART, powered on both sides, and a separate supply for the ESP. Do not assume the board's ground is isolated from mains.
- The ESP8266 uses a software UART on these pins. It is half duplex: the gateway sends a queued command right after a telemetry line, and STOP at once.
- Turning on UART on the dryer repurposes the SWD pins. Disconnect the UART before you use SWD.

## Setup

1. Install this firmware on the dryer ([installation](../docs/installation.md)). Do not install the original project's releases if you want remote control.
2. On the dryer turn on **Settings > Experimental > UART** and restart. **Allow remote start**, on the same page, is on by default since R7 and is stored on the dryer.
3. Copy one board file to the ESPHome folder. In your private `secrets.yaml` set `wifi_ssid`, `wifi_password`, `dryer_api_key` (a unique 32-byte base64 key, for example `openssl rand -base64 32`) and `dryer_ota_password`. Never commit secrets.
4. Validate and install from ESPHome Device Builder, then add the device in Home Assistant.
5. Check live telemetry before you send commands.

**Local files:** to work without GitHub, put `h1ht-common.yaml` and `components/` beside the board file and replace its `packages` and `external_components`:

```yaml
packages:
  h1ht: !include h1ht-common.yaml
external_components:
  - source: {type: local, path: components}
```

## Safety behaviour

- START and RESUME need valid sensors, a closed lid, no self-test, no unacknowledged fault and Allow remote start. A remote start shows no filament reminder: secure the spool first.
- STOP has priority. It does not acknowledge thermal or sensor faults; during a latched fault it keeps heat off and reports a safety interlock.
- If the UART goes quiet for 3.5 s, the ESP marks the dryer offline, clears the numbers and stops sending commands. Some last binary states may stay on screen.
- A timeout is an unknown outcome, not a failure. There is no automatic retry, and no reconnect ever starts a cycle.
- Wi-Fi or ESP failures do not change a running cycle. Keep access to the dryer's own controls and plug.
- Keep Home Assistant and ESPHome on a trusted network; do not forward their ports to the Internet.

## Protocol

### Commands

ASCII lines: `@<id>,<verb>,<unsigned argument>*<CRC16>\n`. The ID is not zero. The CRC is CRC16-CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection, no XOR-out), 4 uppercase hex digits over the text between `@` and `*`. Damaged or invalid lines are dropped.

| Verb | Argument |
| --- | --- |
| `START`, `PAUSE`, `RESUME`, `STOP` | 0 |
| `TEMP` | °C, 45–100 in steps of 5 |
| `TIME` | minutes, 30–5760 in steps of 30 |
| `RH` | % humidity target, 0 = timed |
| `HOLD` | minutes near the humidity target |
| `PROFILE` | profile index |
| `ROTATION` | 0 off, 1 interval, 2 continuous, 3 last enabled mode |
| `FAN` | % manual fan; during a cycle 0 = automatic or 50–100 |
| `ROT_SPEED` | %, 50–200 in steps of 25 |
| `ROT_RUNS` | one-minute runs per 10 minutes, 1–5 |
| `PROGRAM` | packed program, see below |
| `DISPLAY` | 0 normal screen timeout, 1 display economy |
| `NONSTOP`, `PRECISION` | 0 or 1, only while idle |
| `VENTS` | 1 vents at intervals while drying, 0 always open |
| `MAINTAIN` | print maintenance: 0 = by material, or 45–100 in steps of 5. Replaces the current cycle |
| `STORAGE` | smart storage: 0 = off, 1 = by material (R13), or 5–60 %RH in steps of 5 |
| `UPDATE`, `INSTALL` | dryer firmware update, see [remote update](../docs/remote-firmware-update.md#protocol) |

`PROGRAM` bits: 0–3 = (temperature − 45) / 5; 4–11 = minutes / 30; 12–18 = RH; 19–26 = hold minutes / 30; 27–31 = 0. The dryer checks ranges and consistency before it changes anything. Home Assistant exposes it as the `esphome.elegoo_h1_ht_set_drying_program` action (temperature, minutes, humidity, hold_minutes); it does not start a cycle.

Profiles 0–11 are the original built-in materials (PLA, PETG, TPU, ABS, ASA, PET, PP, PC, PA, PAHT-CF, PVA 80, PVA 45), 12 is custom and 13–20 are the saved slots. Since R12, 21–33 are more built-in materials (PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF); older indices keep their meaning, and older dryer firmware refuses 21–33. An empty slot or an inconsistent hold is refused.

Only one command waits at a time, except STOP, which replaces an unprocessed command. A replaced command may already have run. The last ID is deduplicated; there is no replay protection. The CRC detects damage, it is not authentication.

### Telemetry

About once a second the dryer sends comma-separated `key:value` pairs with a `*XXXX` CRC suffix over the text before it. The gateway accepts only lines with a valid CRC.

| Fields | Meaning |
| --- | --- |
| Original fields | temperatures, humidity, fan, heater, lid, vents, phase |
| `remaining_s`, `duration_s`, `rh_target`, `hold_min`, `profile`, `rotation`, `notice`, `remote_start` | program and permission |
| `ack_id`, `ack_code` | last command: 0 none, 1 accepted, 2 busy, 3 range, 4 safety interlock, 5 local confirmation, 6 failed |
| `proto`, `armed`, `fan_set`, `rot_speed`, `rot_runs` | protocol version (3) and settings |
| `rx_bad`, `rx_drop`, `rx_over`, `tx_abort` | UART counters since the dryer started |
| `disp_econ`, `backlight` | display economy and real backlight state |
| `fw_build` | installed build, 15 for R15 |
| `mode` | 0 timed, 1 non-stop, 2 print maintenance, 3 smart storage run |
| `precise`, `storage`, `vents` | precision thermostat, smart storage level, vents at intervals |

The gateway turns off commands that the dryer's protocol version does not know.

### Wi-Fi status for the display

Every 5 seconds the ESP also sends `$<ip>,<rssi>,<ha>,<network>*<CRC16>`: the IPv4 address as one decimal number, the signal as positive −dBm (0 = no Wi-Fi), 1 when Home Assistant is connected, and the network name. The dryer does not reply and forgets the data after 15 seconds.

## Estimates

Dew point and absolute humidity come from the chamber temperature and humidity: they describe the air, not the moisture in the spool. Heater power and energy are estimated from the heater's on-time and the **Nominal heater power for estimate** you enter (0 = off). Energy lives in RAM, skips long gaps, resets when the ESP or the dryer restarts and excludes fan, motor and electronics.

## Validation

From `firmware/`, with LVGL 8.3.11 and ARM GCC:

```sh
make test package
python3 hardware_test.py build/h1ht-beta-0.21.bin
python3 ../esphome/gateway_test.py build/h1ht-beta-0.21.bin
```

`hardware_test.py` needs Unicorn 2.1.4 and the matching ARM `nm`. `gateway_test.py` runs on Linux and drives the dryer firmware in Unicorn from the real gateway configuration, over a half-duplex link like the D1 Mini's. Validate both board files with `esphome config` and test secrets. The owner compiles and installs the ESPHome build from Home Assistant Device Builder.

R15 passed the clean ARM build, unit, touchscreen and emulator tests, the gateway test and ESPHome validation of both board files. Physical tests on the real dryer are listed in the [installation guide](../docs/installation.md#first-trial-on-a-real-dryer).
