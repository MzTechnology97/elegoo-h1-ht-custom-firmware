# Home Assistant integration

**English** · [Italiano](home-assistant.it.md)

Revision R15, experimental. Installation and wiring: [installation.md](installation.md). Serial protocol: [ESPHome setup](../esphome/README.md). Dryer updates: [remote firmware update](remote-firmware-update.md).

## How it fits together

The dryer board (GD32) runs the drying cycle, the heater, fan, vents, rotation, watchdog and every safety check. ESPHome on the D1 Mini is a local gateway with the encrypted native API; Home Assistant shows the real state and sends requests that the dryer checks before it accepts them. No MQTT or cloud is needed. If the ESP or Home Assistant goes down, a running cycle goes on.

Short setup (full steps in the [installation guide](installation.md)):

1. Install this firmware on the dryer and turn on **Settings > Experimental > UART**.
2. Copy **one** board file, [elegoo-h1-ht-d1-mini.yaml](../esphome/elegoo-h1-ht-d1-mini.yaml) or [elegoo-h1-ht.yaml](../esphome/elegoo-h1-ht.yaml) (ESP32-C3), to the ESPHome folder (often `/config/esphome`). It loads the rest from GitHub.
3. In your private `secrets.yaml` set `wifi_ssid`, `wifi_password`, `dryer_api_key` (a unique 32-byte base64 key) and `dryer_ota_password`.
4. Validate, compile and install with ESPHome Device Builder, then add the device in **Settings > Devices & services**.
5. Before you send commands, check **Dryer UART online**, the protocol version, temperatures and humidity.

Do not expose the native API, OTA or debug services to the Internet.

## Entities

Names are the display names from the YAML. Entity IDs depend on your device name and history: check them on your system. Each control exists once. On the device page, Home Assistant lists them in four groups:

| Device page group | Entities |
| --- | --- |
| Controls | **Dryer** (start, stop, target temperature and mode, see [Thermostat card](#thermostat-card)), Pause drying, Filament profile, Drying duration (30–5760 min, 30 min steps), Humidity target (0 = timed, up to 99%), Humidity hold (30 min steps), Spool rotation (Off / Interval / Continuous), Manual fan duty (0–100%) |
| Sensors | Chamber temperature, Chamber humidity, Dew point, Absolute humidity, Dryer phase, Remaining time, Time at target, Last command result, Lid open, Estimated heater power, Estimated heater energy, Dryer firmware (update), Dryer firmware status |
| Configuration | Smart storage level (Off, By material, 5–60%), Vents at intervals, Precision thermostat, Display economy, Rotation speed (50–200%, 25% steps), Rotation runs per interval (1–5), Nominal heater power for estimate (0 = off), Reinstall dryer firmware |
| Diagnostic | Heater temperature, Fan speed, Fan duty, Fault code, Heater active, Exhaust closed, Inlet closed, Exhaust fault, Inlet fault, Dryer UART online, Remote start ready, Local remote start permission, Dryer protocol version, Display economy available, Display backlight active, WiFi RSSI, ESP uptime, ESP reset reason, UART frame counters |

**Removed in the December 2026 cleanup** because the Dryer card does the same: the buttons Start drying, Resume drying, Stop drying and Start print maintenance, the switches Non-stop drying and Spool rotation enabled, and Target temperature, Profile index and Dryer mode. After the ESPHome update Home Assistant shows them as unavailable: delete them from **Settings > Entities**, and move cards and automations to the Dryer entity (`climate.set_hvac_mode`, `climate.set_temperature`, `climate.set_preset_mode`).

Every value is read back from the dryer, never assumed. A command that times out has an unknown result: look at the real state. There is no automatic retry.

## Thermostat card

The **Dryer** climate entity shows and controls the dryer's own thermostat. ESPHome does not regulate heat, and the card changes only when telemetry shows what the dryer accepted.

| Card | Dryer |
| --- | --- |
| Current temperature and humidity | Chamber readings; unknown while the dryer is offline |
| Target, 45–100 °C in 5 °C steps | Temperature of the **heater**, see below. Works while idle, paused and during a cycle; during print maintenance it changes the hold temperature. It never starts heat |
| Heat | Starts the program, or resumes a pause or an interrupted cycle. Needs Allow remote start and the usual checks |
| Off | Stops the cycle, print maintenance or a smart storage run. During a dryer firmware transfer it cancels the transfer |
| Heating / Idle / Off | Heater on / cycle open with the heater off, including a pause / no cycle |
| Preset | The dryer's mode, see below |

| Preset | What it does when chosen | Shown when |
| --- | --- | --- |
| Timed | The next start dries for Drying duration, or until Humidity target is held for Humidity hold. Choose it while the dryer is off; Heat starts it. It turns smart storage off | the dryer is off with smart storage off, or drying in this mode |
| Non-stop | The next start dries with no end, until Off. Choose it while the dryer is off; Heat starts it. It turns smart storage off | the dryer is off with smart storage off, or drying in this mode |
| Print maintenance | Starts at once: holds the spool warm, until Off. It replaces a running cycle | it is running |
| Smart storage | Turns smart storage on, at the last Smart storage level (By material the first time). The dryer stays off and starts warming the spool by itself when the chamber reaches that humidity | the dryer is off with smart storage on, or warming in a storage run |

Pause is the only command the card does not have: use **Pause drying**, and Heat to resume.

A single `climate.set_temperature` call with `hvac_mode: heat` only changes the temperature. Call `climate.set_hvac_mode` separately to start. While offline the card keeps its last mode, so also show **Dryer UART online**. **Last command result** gives the reason for a refusal.

**About the temperature:** the target is the heater temperature. The chamber sensor reads much lower: about 63 °C with an 85 °C target and about 67 °C with 90 °C and the fan at 100%. The sensor sits in the air duct under the spool tray, before the heater, so the air at the spool may be warmer than it shows; a probe measurement is planned. A filament that needs 80 °C air, such as PA6-CF, may dry more slowly than its data sheet says.

## Functions

**No remote limits (R7).** Home Assistant can do everything the display can: temperatures up to 100 °C, non-stop drying, precision thermostat, spool speeds up to 200%. A remote target above 85 °C turns on the dryer's high-temperature setting by itself. Since R8 it stays on, also after a power loss, until you set 85 °C again on the display. Keep targets at 90 °C or below: at about 95 °C the heater's own thermostat cuts.

**Changes during a cycle (R8).** Target temperature and Drying duration also work while drying, here and on the display. The duration is the total, so time already done counts: a duration shorter than that ends the cycle. A new temperature keeps the time left and restarts Time at target. Other program settings still need a pause.

**Fixed fan speed (R9).** During a cycle, Manual fan duty sets the drying fan: 50–100%, or 0 for the automatic 80–90%. The dryer keeps that speed for later cycles, also after a restart. While no cycle runs, the same control is the manual fan, so it shows 0 even when a drying speed is stored. Less than 50% is refused because it leaves too little air over the heater.

**Vents at intervals (R10).** Normally both vents stay open once the heater is warm, so warm air keeps leaving. With this switch on they open 6 minutes every 30 while drying. In the first trial (90 °C, fan 100%) the chamber averaged 68.0 °C against 67.4 °C with the vents open. The effect on drying is not measured yet: moisture leaves only during the openings, so compare the spool's weight. It works during a cycle and is saved. Print maintenance and smart storage ignore it. The same switch is under **Settings > Experimental** on the display; it is off by default.

**What remote commands cannot override:** open lid, invalid sensors, over-temperature, vent faults, a self-test, the Allow remote start setting and an unacknowledged fault. Faults are acknowledged only on the display.

### Drying presets by material

Since R14 each built-in preset has its own humidity level. The cycle stops early when chamber humidity stays at or below that level, plus 2%, for 4 hours. Otherwise it runs its 8 hours.

| Material | Stops early at |
| --- | --- |
| PLA, PLA-CF, PETG, PETG-CF, PCTG | 15% RH |
| TPU, ABS, ABS-GF, ASA, ASA-CF, PET, PET-CF, PP, HIPS, PBT, PVB, PVA (45 °C) | 10% RH |
| PC, PC-ABS, PA, PAHT-CF, PA6-CF, PA12-CF, PPA-CF, PVA (80 °C) | 5% RH |

Warm air reads low humidity whatever the spool holds: on the real dryer the chamber read 9–12% RH after 10 minutes with an 85–90 °C target, and 14–15% at 50 °C. So the 4 hours are the shortest drying, and materials at 5% normally keep the full 8 hours. These are starting values chosen for this fork, not manufacturer data; weigh the spool to check them.

Humidity target and Humidity hold show the preset's values. A new temperature or time, here or on the display, switches to a timed Custom program, as before R14. A new Humidity target or Humidity hold switches to Custom and keeps the rest; 0 makes it timed. **Save current as preset** keeps the level.

### Print maintenance

Holds the filament warm while it feeds a printer, until you stop it. Rotation turns off. Start it from **Options** on the display, with the **Print maintenance** preset of the Dryer card, or with the `start_print_maintenance` action and a temperature (0 = by material). It does not restart after a power loss. A normal drying start replaces it.

| Material | Hold |
| --- | --- |
| PLA, PLA-CF, PVA, PVB | 45 °C |
| PETG, PETG-CF, PCTG, TPU | 50 °C |
| PP, HIPS | 55 °C |
| ABS, ABS-GF, ASA, ASA-CF, PC-ABS, PET, PET-CF, PBT | 60 °C |
| PC, PA, PAHT-CF, PA6-CF, PA12-CF, PPA-CF | 65 °C |
| Custom and saved profiles | Drying temperature − 15 °C, between 45 and 65 °C |

These are starting values chosen for this fork, not manufacturer data. Check that the material does not soften on the spool.

<p align="center">
  <img src="images/print-maintenance.png" width="320" alt="Start print maintenance">
  <img src="images/home-maintenance.png" width="320" alt="Home screen during print maintenance">
</p>

### Connected printer

Print maintenance can follow a 3D printer by itself. [home-assistant-printer.yaml](home-assistant-printer.yaml) is a Home Assistant package with two helpers and one automation:

- **Dryer printer** chooses the printer the dryer feeds, or None. Klipper printers through the Moonraker integration and Bambu Lab printers through the Bambu Lab integration work; any printer with a print state sensor can be added.
- **Automatic maintenance while printing** turns the function on and off.

When the chosen printer starts printing, the dryer starts print maintenance at the temperature of the material: the active external spool on a Bambu Lab printer, otherwise a material name in the file name, such as `part_PETG-CF.gcode`. An unknown material uses the dryer's selected profile. When the print ends, is cancelled or fails, print maintenance stops. The automation never interrupts a drying cycle: if the dryer is busy it only writes a logbook entry.

Copy the file to `/config/packages/`, change the entity IDs of the printers to yours and restart Home Assistant. The [dryer card](#dryer-card) shows both helpers.

### Smart storage

Since R15, turning Smart storage on from Home Assistant needs **Allow remote start** on the display, because a storage run heats by itself; without it the dryer refuses the change. Turning it off always works.

**Smart storage level** is the chamber humidity at which the dryer starts by itself: Off, **By material**, or a fixed 5–60%. A run starts when the lid is closed, humidity stays at or above the level for 5 minutes and nobody has touched the display for 60 seconds. It holds the maintenance temperature for 2 hours, or the material's time, and ends at most 2 hours later. The next check comes at least 2 hours later, because warm air reads low humidity. After power-on it waits 10 minutes. STOP ends the current run and leaves the mode on. A fault blocks further runs until it is acknowledged.

With **By material** (R13) each built-in material has its own level and time; the temperature is its print maintenance temperature:

| Material | Starts at | Warms for |
| --- | --- | --- |
| PP | 45% RH | 2 h |
| PLA, ABS, ASA, HIPS | 40% RH | 2 h |
| PETG, PET, PLA-CF, PCTG, ABS-GF, ASA-CF | 35% RH | 2 h |
| PETG-CF, PET-CF, PBT | 30% RH | 2 h |
| TPU, PVB, PC-ABS | 30% RH | 3 h |
| PC, PA12-CF | 25% RH | 3 h |
| PA, PAHT-CF, PA6-CF | 20% RH | 4 h |
| PVA, PPA-CF | 15% RH | 4 h |
| Custom and saved profiles | 10% RH above their humidity target (15–60%), else 30% | 2 h |

A run ends 2 hours after its time at temperature at the latest. A fixed level keeps 2 hours for every material.

The dryer does this alone, without Wi-Fi or Home Assistant. **It heats unattended**: leave it off until the dryer has passed supervised trials.

<p align="center">
  <img src="images/smart-storage.png" width="320" alt="Smart storage level">
  <img src="images/smart-storage-material.png" width="320" alt="Smart storage by material">
  <img src="images/home-storage.png" width="320" alt="Home screen with smart storage on">
</p>

### Wi-Fi status on the dryer

The ESP sends its address, signal, network name and Home Assistant link every 5 seconds. An icon in the left bar of the display shows it: teal = connected to Home Assistant, amber = weak signal or no Home Assistant, red = no Wi-Fi or no ESP. Tap it, or open **Settings > Wi-Fi module**, for details.

### Rotation, recovery and display economy (R3)

- Spool rotation is off on factory defaults, after STOP and after a normal end. **Spool rotation** chooses Off, Interval or Continuous. Rotation is a global setting, not part of each profile.
- After a real power loss, an interrupted timed cycle resumes with its remaining time, even if idle startup is off. Manual pause, faults, non-stop mode and software resets are not resumed. No network reconnect starts a cycle.
- **Display economy** keeps the backlight off during remote use; a touch wakes it for 30 seconds, and faults and the lid still wake it. It switches only the backlight, not the LCD; no current saving is measured.

## Atomic program action

```yaml
action: esphome.elegoo_h1_ht_set_drying_program
data:
  temperature: 65
  minutes: 480
  humidity: 20
  hold_minutes: 60
```

It changes the program, not the running state: start is a separate guarded command. The hold must be shorter than the duration and needs a humidity target above 0. Check the exact action name in **Developer tools**.

## Dryer card

A dashboard card made for this dryer: status, time left, temperature and humidity, the buttons valid in the current phase, mode, connected printer, program and the dryer update. It is one file, [dist/elegoo-h1-ht-card.js](../dist/elegoo-h1-ht-card.js), with no other cards needed. Labels follow the Home Assistant language: Italian or English.

From card 1.2.0 the dryer is a scalable, inline vector illustration, with a rotating spool during an active cycle when Interval or Continuous rotation is selected, orange accents when the actual Heater active sensor is on, and a muted appearance while offline. Rotation is an indication of the configured mode, not live motor movement; the gateway does not report instantaneous spool rotation. The illustration respects reduced-motion preferences. Temperature, humidity, cycle progress, heater, fan and lid have a responsive layout for dark and light themes. The previous static illustration remains available with `illustration: static`.

The card on the real dryer during a drying cycle with continuous rotation: heater on (left) and heater pausing at temperature (right).

<p align="center">
  <img src="images/ha-card-anim-dark.gif" width="380" alt="Animated dryer card: the spool turns and the heater glows orange">
  <img src="images/ha-card-anim-light.gif" width="380" alt="Animated dryer card in the light theme: the spool turns while the heater pauses">
</p>

<p align="center">
  <img src="images/ha-card.png" width="380" alt="Dryer card in Home Assistant, dark theme">
  <img src="images/ha-card-light.png" width="380" alt="Dryer card in Home Assistant, light theme">
</p>

[![Open your Home Assistant and add the dryer card from the Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

**Install from the Marketplace** (Home Assistant 2026.11 or later, where HACS is built in): the button above opens the card in your Marketplace; choose **Install**. By hand: **Settings > Marketplace**, **Add from link**, enter `https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware` and choose type **Dashboard** if asked, then install **Elegoo H1 HT dryer card**. The card is published as a GitHub pre-release, so turn on **Pre-release** for it. The Marketplace adds the dashboard resource itself; reload the page afterwards. With HACS on older versions: HACS > three dots > **Custom repositories**, same address, type **Dashboard**. Without either, copy the file to `/config/www/` and add `/local/elegoo-h1-ht-card.js` as a JavaScript module under **Settings > Dashboards > Resources**.

Then add a card, or paste [home-assistant-card.yaml](home-assistant-card.yaml):

```yaml
type: custom:elegoo-h1-ht-card
printer: input_select.dryer_printer
auto_maintenance: input_boolean.dryer_auto_maintenance
```

| Option | Default | Use |
| --- | --- | --- |
| `prefix` | `elegoo_h1_ht` | Start of the entity IDs of the ESPHome device |
| `climate` | `climate.<prefix>_dryer` | The Dryer entity, if Home Assistant gave it another ID (for example after assigning an area) |
| `printer`, `auto_maintenance` | none | The two helpers of the [connected printer](#connected-printer); without them the rows are hidden |
| `name` | Elegoo H1 HT | Title |
| `controls` | `true` | `false` shows the status only |
| `illustration` | `vector` | `static` uses the embedded WebP illustration from 1.1.0 instead |

The card sends the same commands as the Dryer entity, so the dryer's own protections apply. Program rows appear only while the dryer is idle or paused. **Install** asks for a confirmation first. Tap the top part for the Dryer entity's details.

## Notifications

Useful automations: notify on Finished, on a fault code above 0, on UART disconnect and on a dryer update. Trigger on changes, not on states, to avoid repeats. Never start a cycle automatically after a reconnect, a fault or a reset.

Energy is an estimate from the heater's on-time and the wattage you enter. It excludes fan, motor and electronics, skips long gaps and resets when the ESP restarts.

## Dryer firmware update

Two updates exist:

- **ESPHome firmware:** normal ESPHome OTA, compiled in Home Assistant.
- **Dryer firmware:** the Update entity sends the dryer image contained in the ESPHome firmware to the GD32. **Dryer firmware status** shows the stage, the reason for a refusal and the result.

A new dryer release therefore needs an ESPHome update first. Installation is always manual and takes about 8 minutes. During it other commands are refused; turning the Dryer card **Off** cancels the transfer. Conditions and recovery: [remote firmware update](remote-firmware-update.md).

## Checks still open

- [ ] 30 minutes idle with the D1 Mini on the dryer's 3.3 V.
- [ ] Long print maintenance and smart storage thresholds on real filament.
- [ ] Power cuts during a cycle and during an update.
- [ ] A spool-side temperature measurement.
