# ELEGOO H1 HT Custom Firmware: remote control fork

**English** · [Italiano](README.it.md)

This fork of [Lukas Hilverda's custom firmware](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware) for the **ELEGOO H1 HT filament dryer** adds Wi-Fi control. A Wemos D1 Mini sits inside the dryer and runs ESPHome. With it, Home Assistant can do everything the touchscreen does, and you can update the dryer firmware without opening the dryer again.

**Current revision: Beta 0.21-R15** · experimental · [MIT License](LICENSE)

[![Open your Home Assistant and add the dryer card from the Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

This button opens your Home Assistant at the Marketplace page of the [dryer card](docs/home-assistant.md#dryer-card): choose **Install** and reload the page.

<p align="center">
  <img src="docs/images/home-drying.png" width="400" alt="Home screen during a humidity-controlled drying cycle">
  <img src="docs/images/wifi-module-page.jpg" width="250" alt="Wi-Fi module page on a real dryer">
</p>

> [!WARNING]
> This is unofficial, experimental firmware. It runs on a real dryer, but heating, faults, recovery and long cycles are not yet qualified. Stay near the dryer during cycles and keep a copy of the factory firmware. Unplug the dryer before you open it.

## What this fork adds

| Feature | What it does |
| --- | --- |
| Home Assistant control | Start, pause, resume and stop. Set temperature, time, humidity target, profile, rotation, fan and every other display setting |
| Dryer card | A Home Assistant dashboard card for this dryer, installed from the Home Assistant Marketplace (HACS): status, buttons, program, connected printer and updates |
| Thermostat card | A Home Assistant climate entity that shows the dryer's real state; its presets choose Timed, Non-stop, Print maintenance or Smart storage |
| 25 built-in materials | 13 more presets than stock (R12): PLA-CF, PETG-CF, PCTG, PVB, HIPS, PBT, ABS-GF, ASA-CF, PC-ABS, PET-CF, PA6-CF, PA12-CF, PPA-CF, on the **More** tab |
| Dryer updates over Wi-Fi | Install a new dryer firmware from Home Assistant in about 8 minutes. microSD is needed only once |
| Changes during a cycle | Change the target temperature and the duration without stopping |
| Fixed fan speed | Choose 50–100% for the drying fan, or keep the automatic speed |
| Vents at intervals | Keep the vents closed and open them 6 minutes every 30, to keep more heat inside |
| Print maintenance | Keep the filament warm while it feeds a printer, until you stop it |
| Connected printer | Print maintenance starts and stops with a Klipper or Bambu Lab print, at the temperature of its material |
| Smart storage | Start a short warm-up by itself when the chamber humidity rises; By material (R13) uses each material's own level, time and temperature |
| Humidity end by material | Each built-in preset stops after at least 4 hours once the chamber holds its humidity level, otherwise after 8 hours (R14) |
| Wi-Fi status | An icon and a page on the display show the network, address, signal and Home Assistant link |
| Temperatures up to 100 °C | A higher limit, with a warning. Keep 90 °C or less: see [Temperature](#temperature) |

Everything from the original firmware stays: timed and humidity drying up to 96 hours, custom profiles, live graphs, power-loss recovery, spool rotation, diagnostics and the error log. See the [original project](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware) for those.

## How it works

```
Home Assistant  ⇄  Wi-Fi  ⇄  D1 Mini (ESPHome)  ⇄  serial wires  ⇄  dryer board (GD32)
```

The dryer board still runs the cycle and every safety check: heater, sensors, fan, vents, lid and faults. The D1 Mini only passes messages. If Wi-Fi or Home Assistant goes down, a running cycle goes on, and nothing starts by itself when they come back. No cloud and no MQTT are needed.

The D1 Mini takes power and data from the dryer's 6-pin debug header. Four short wires are enough.

| Wiring | On the board |
| --- | --- |
| ![D1 Mini with its wires](docs/images/d1-mini-connections.jpg) | ![Wires on the 6-pin header](docs/images/d1-mini-header.jpg) |
| **Double-sided tape on the back** | **Mounted inside the dryer** |
| ![Tape on the back of the D1 Mini](docs/images/d1-mini-tape.jpg) | ![D1 Mini fixed inside the dryer](docs/images/d1-mini-mounted.jpg) |

![Wiring diagram](docs/images/d1-mini-wiring-en.svg)

## Screenshots

The [dryer card](docs/home-assistant.md#dryer-card) in Home Assistant, dark and light theme:

<p align="center">
  <img src="docs/images/ha-card.png" width="380" alt="Dryer card in Home Assistant, dark theme">
  <img src="docs/images/ha-card-light.png" width="380" alt="Dryer card in Home Assistant, light theme">
</p>

<p align="center">
  <img src="docs/images/ha-card-anim-dark.gif" width="380" alt="Animated dryer card during a drying cycle: the spool turns and the heater glows orange">
</p>

Touchscreen pages of R14 and R15, generated by the firmware's own preview test with example readings.

<p align="center">
  <img src="docs/images/home.png" width="300" alt="Home screen, idle">
  <img src="docs/images/options.png" width="300" alt="Options with print maintenance and smart storage">
  <img src="docs/images/home-maintenance.png" width="300" alt="Home screen during print maintenance">
  <br>
  <img src="docs/images/print-maintenance.png" width="300" alt="Start print maintenance">
  <img src="docs/images/smart-storage.png" width="300" alt="Smart storage humidity level">
  <img src="docs/images/wifi-module.png" width="300" alt="Wi-Fi module page">
  <br>
  <img src="docs/images/manual-fan.png" width="300" alt="Fan speed for drying">
  <img src="docs/images/experimental-vents.png" width="300" alt="Experimental settings with vents at intervals">
  <img src="docs/images/temperature-unlock.png" width="300" alt="High temperature warning">
  <br>
  <img src="docs/images/humidity-drying.png" width="300" alt="Humidity-controlled drying settings">
  <img src="docs/images/drying-graph.png" width="300" alt="Temperature and humidity graph">
  <img src="docs/images/about.png" width="300" alt="About page with both authors">
  <br>
  <img src="docs/images/presets.png" width="300" alt="Built-in materials">
  <img src="docs/images/more-presets.png" width="300" alt="More materials, added in R12">
</p>

[All screenshots](docs/images/)

## Results on a real dryer

First trials from 17 December 2026, with a D1 Mini V4. They are short trials: they do not prove the dryer can run unattended.

| Test | Result |
| --- | --- |
| First installation from microSD | Works with a 32 GB card; a 2 GB card was ignored |
| Data in Home Assistant | Temperatures, humidity, fan, lid and vents all arrive |
| Start from Home Assistant | Works |
| Dryer update over Wi-Fi | R7 to R8 in 8 minutes 20 seconds, settings kept. Later updates up to R10 also worked |
| Power from the dryer's 3.3 V | No D1 Mini restart in about 30 minutes, also with the heater on |
| 100 °C target | Not reached: the heater's own thermostat seems to cut at about 95 °C |
| 90 °C target, fan at 100% | 45 minutes without errors; chamber about 67 °C, humidity 9.8% |
| Vents at intervals, same settings | 76 minutes without errors; chamber 68.0 °C on average, against 67.4 °C |

Still to test: 30 minutes idle, long print maintenance, smart storage, long cycles. The full list is in the [installation guide](docs/installation.md#first-trial-on-a-real-dryer).

### Temperature

The target temperature controls the **heater**, not the air around the spool. The chamber sensor reads much lower: about 67 °C with a 90 °C target and the fan at 100%.

That sensor sits in the air duct under the spool tray, next to the fan intake and before the heater, so it probably reads air that is coming back from the chamber. The air that reaches the spool may be warmer. A measurement with a probe beside the spool is planned. Until then, use the chamber reading to compare settings, not as the spool's temperature.

At about 95 °C the heater's thermostat opens and the heat stops, so targets above 90 °C bring nothing.

## Install

The full step-by-step guide, with photos and checks, is in **[docs/installation.md](docs/installation.md)**. In short:

1. Put the dryer on factory firmware v1.2.5, then install this firmware **once from microSD**. The package is on the [Releases page](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases). The factory firmware cannot receive updates over Wi-Fi.
2. Install ESPHome on a D1 Mini with [esphome/elegoo-h1-ht-d1-mini.yaml](esphome/elegoo-h1-ht-d1-mini.yaml). It loads everything else from this repository.
3. With the dryer unplugged, wire the D1 Mini to the 6-pin header and fix it inside.
4. On the display, turn on **Settings > Experimental > UART** and check **Allow remote start**.
5. Add the device in Home Assistant. From now on you update the dryer from there.
6. Add the [dryer card](docs/home-assistant.md#dryer-card) to Home Assistant with one click, then choose **Install**:

   [![Open your Home Assistant and add the dryer card from the Marketplace](https://my.home-assistant.io/badges/marketplace_repository.svg)](https://my.home-assistant.io/redirect/marketplace_repository/?owner=MzTechnology97&repository=elegoo-h1-ht-custom-firmware&category=plugin)

Supported hardware: ELEGOO H1 HT with mainboard SPA001-MB V1.2 (GD32F303VET6). An ESP32-C3 also works, with [esphome/elegoo-h1-ht.yaml](esphome/elegoo-h1-ht.yaml).

**Get the firmware:** prebuilt packages are on this fork's [Releases page](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases), or build it as described below. Do not install the original project's releases: they do not have the remote control.

## Update

1. In ESPHome, install the D1 Mini again: the dryer firmware travels inside it.
2. With the dryer idle and cool, press **Install** on **Dryer firmware** in Home Assistant.
3. Wait for "Dryer firmware updated".

Nothing installs by itself, and no cycle starts after an update. If an update fails, the installed firmware stays untouched; if a new version does not start, microSD brings the dryer back. Details: [remote firmware update](docs/remote-firmware-update.md).

## Build from source

The firmware is C++17 with LVGL 8.3.11. On Linux or WSL you need Git, GNU Make, binutils, Python 3, a C++17 compiler, and the `arm-none-eabi` GCC toolchain with newlib (`libc_nano`).

```sh
git clone --depth 1 --branch v8.3.11 https://github.com/lvgl/lvgl.git lvgl
cd firmware
make test package
```

| Command | Result |
| --- | --- |
| `make test` | Host tests of the cycle, settings, commands and updater |
| `make preview` | Runs the touchscreen on the host and saves every page as an image |
| `make package` | `firmware/build/ELEGOO_H1_HT_Beta_0.21_Remote-R15.zip`, the microSD package |
| `make release` | Also puts the update image in the ESPHome component |

With Unicorn 2.1.4 installed, `python3 hardware_test.py build/h1ht-beta-0.21.bin` runs the firmware in an emulated GD32, and `python3 ../esphome/gateway_test.py build/h1ht-beta-0.21.bin` drives it from the real ESPHome configuration. Software tests do not prove physical safety.

## Documentation

| Topic | English | Italiano |
| --- | --- | --- |
| Installation, wiring and first trials | [installation.md](docs/installation.md) | [installation.it.md](docs/installation.it.md) |
| Home Assistant entities and functions | [home-assistant.md](docs/home-assistant.md) | [home-assistant.it.md](docs/home-assistant.it.md) |
| Dryer firmware update over Wi-Fi | [remote-firmware-update.md](docs/remote-firmware-update.md) | [remote-firmware-update.it.md](docs/remote-firmware-update.it.md) |
| ESPHome setup and serial protocol | [esphome/README.md](esphome/README.md) | [esphome/README.it.md](esphome/README.it.md) |
| Roadmap | [ROADMAP.md](docs/ROADMAP.md) | [ROADMAP.it.md](docs/ROADMAP.it.md) |
| Home Assistant dryer card (HACS) and connected printer | [dryer card](docs/home-assistant.md#dryer-card), [connected printer](docs/home-assistant.md#connected-printer) | [scheda](docs/home-assistant.it.md#scheda-dellasciugatore), [stampante collegata](docs/home-assistant.it.md#stampante-collegata) |

Documents from the original project, in English: [hardware](docs/HARDWARE.md), [feature specifications](docs/FEATURES_SPECS.md), [UART telemetry](docs/uart-experiment.md), [drying research](docs/drying-research/README.md), [Beta 0.18](docs/beta-0.18.md) and [Beta 0.17](docs/beta-0.17.md) notes.

## Credits and license

- **Original firmware:** [Lukas Hilverda](https://github.com/lukashilverda), [elegoo-h1-ht-custom-firmware](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware). Bugs in the base firmware go to [its issue tracker](https://github.com/lukashilverda/elegoo-h1-ht-custom-firmware/issues).
- **Remote control fork:** [MzTechnology97](https://github.com/MzTechnology97).

Both names are on the dryer's **Settings > About** page. The source is released under the [MIT License](LICENSE). This is an independent community project, not official ELEGOO firmware.
