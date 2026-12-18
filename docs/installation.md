# Installation: firmware, D1 Mini and Home Assistant

**English** · [Italiano](installation.it.md)

Technical details of the update: [remote-firmware-update.md](remote-firmware-update.md).

**Status:** on a real dryer, the microSD installation, the D1 Mini wiring, the data in Home Assistant and updates over Wi-Fi all work ([results](#first-trial-on-a-real-dryer)). On your dryer, step 4 checks it.

## In short

- The **first** installation is always from microSD: the factory firmware cannot take updates from the D1 Mini.
- After that you update from Home Assistant, in about 8 minutes, without opening anything.
- microSD stays the way to recover the dryer if a version does not start. There is no automatic return to the previous version.

## What you need

- [ ] 2.5 mm hex key.
- [ ] SDHC microSD card from 4 to 32 GB, formatted FAT32. In the trial a 2 GB card was ignored and a 32 GB card worked.
- [ ] A Wemos D1 Mini (ESP8266) already working in Home Assistant with [elegoo-h1-ht-d1-mini.yaml](../esphome/elegoo-h1-ht-d1-mini.yaml). See [ESPHome setup](../esphome/README.md).
- [ ] Multimeter, 4 short wires with 2.54 mm female connectors, two 1 kΩ resistors, a 470 µF and a 100 nF capacitor.
- [ ] The firmware package `ELEGOO_H1_HT_Beta_0.21_Remote-R15.zip`. Download it from the [Releases page](https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/releases), or build it with `make package` (see the [README](../README.md#build-from-source)); it lands in `firmware/build/`.
- [ ] The factory ELEGOO v1.2.5 package, to go back: [ELEGOO guide](https://wiki.elegoo.com/en/filament-dryer/h1-ht/firmware-update-guide).

## Step 1: first installation from microSD

1. On the display, check that **Settings > About** shows **v1.2.5**. If it shows something else, install v1.2.5 first.
2. Copy `ELEGOO_DryerBox.bin` from the package to the root of an empty microSD card. Do not rename it.
3. Take out the spool, switch off and **unplug the dryer**.
4. Lay the dryer on its side, remove the four screws of the bottom cover and gently lift the front of the inner tray. The slot is at the top, behind the display. Mind the cables.
5. Insert the card with the contacts towards the display, until it clicks. Close up.
6. Stand the dryer up and switch it on. The update starts by itself: **do not switch off or remove the card** until it restarts.
7. **Settings > About** must show **Beta 0.21-R15**, with both authors.

A microSD installation may erase settings and profiles: write down the ones you need first.

![About page](images/about.png)

## Step 2: wiring the D1 Mini

You have to open the dryer again to take out the card: wire the D1 Mini at the same time, always **unplugged**. The D1 Mini takes data and power from the 6-pin header at the top left of the SPA001-MB V1.2 board.

**Before you mount it**, update the D1 Mini from ESPHome: it must already show the **Reinstall dryer firmware** button.

![Wiring diagram](images/d1-mini-wiring-en.svg)

A real build with a D1 Mini V4. The colours are the ones of this build: red 3V3, black GND, white CLK, green DIO.

| Wiring | Header on the board |
| --- | --- |
| ![D1 Mini with its wires](images/d1-mini-connections.jpg) | ![Wires on the header](images/d1-mini-header.jpg) |
| **Double-sided tape on the back** | **In place** |
| ![Tape on the back of the D1 Mini](images/d1-mini-tape.jpg) | ![D1 Mini fixed to the wall](images/d1-mini-mounted.jpg) |

The photos do not show the capacitor and the insulation of the free pins yet: add them.

### Header pins

Board seen with the "SPA001-MB V1.2" label upright, header at the top left:

| | Left | Middle | Right |
| --- | --- | --- | --- |
| Row towards the edge | 5 = RST | 3 = CLK | 1 = DIO |
| Row towards the processor | 6 = GND | 4 = GND | 2 = 3V3 |

This layout was read from the labels in a photo: **confirm it with a multimeter** (continuity, unplugged) before you connect anything.

- [ ] The two GND pins, 4 and 6, beep together. This proves which row is which.
- [ ] Pin 2 beeps with the wide tab of the `AMS1117-3.3` regulator.
- [ ] Pin 2 does **not** beep with GND.

### Wires

| Header | D1 Mini |
| --- | --- |
| 2 = 3V3 | **3V3** (never 5V) |
| 4 = GND | G |
| 3 = CLK (dryer sends) | D1 (GPIO5), with a 1 kΩ resistor in series |
| 1 = DIO (dryer receives) | D2 (GPIO4), with a 1 kΩ resistor in series |
| 5 = RST, 6 = GND | **free** |

- At the solder joint or connector near the D1 Mini: a 470 µF capacitor (6.3 V or more) between 3V3 and G, with the right polarity, plus a 100 nF one. They absorb the Wi-Fi current peaks.
- The resistors limit the current if the two data wires are swapped.
- Short wires, under 15 cm.
- Insulate the D1 Mini (sleeve or small box) and fix it away from the heater, the fan and the mains cables.

### Safety rules

- **Never connect the D1 Mini's USB while it is wired to the dryer.** The two supplies would fight, and the dryer's ground may not be isolated from mains. To use USB, unplug the header first.
- With this build no isolator is needed, because the D1 Mini talks only over Wi-Fi and stays closed inside. You need one if you power it from another source or connect it to a computer.
- Close the cover before you plug the dryer in. Do not touch the board while it is plugged in.

### Is the 3.3 V supply enough?

Probably, but **it is not measured**. The D1 Mini draws about 80 mA on average, with short peaks of 300–400 mA. The `AMS1117-3.3` is rated about 1 A, but it also feeds the processor and the display, and we do not know how much they draw. If it were not enough, the dryer or the D1 Mini would restart by themselves: step 3 checks this before you use heat.

Optional: the D1 Mini can measure its own 3.3 V. Add this under `sensor:` in your YAML, with nothing connected to pin A0:

```yaml
  - platform: adc
    pin: VCC
    name: "3.3 V supply"
    update_interval: 10s
```

The reading is approximate and misses the shortest dips.

## Step 3: turn it on from the display

1. **Settings > Experimental > UART**: turn it on and confirm the restart.
2. On the same page, check that **Allow remote start** is on (it is on by default since R7).
3. In Home Assistant, check:
   - [ ] **Dryer UART online** is on;
   - [ ] temperature and humidity look right;
   - [ ] **Dryer firmware** shows **R15** installed;
   - [ ] **ESP invalid telemetry frames** does not keep growing;
   - [ ] on the display, the Wi-Fi icon at the bottom left is teal. Tap it to see network, IP address and signal.

| On the display | On a real dryer |
| --- | --- |
| ![Experimental settings](images/experimental.png) | ![Wi-Fi module page](images/wifi-module-page.jpg) |

If nothing arrives, see [troubleshooting](#if-something-goes-wrong). Then leave everything on for **30 minutes without starting a cycle** and check the supply:

- [ ] **ESP uptime** keeps growing and never restarts from zero;
- [ ] the display does not restart or flicker;
- [ ] if you added the measurement, the voltage stays between 3.2 and 3.4 V.

If one of these checks fails, do not go on to step 4: see troubleshooting.

## Step 4: test the remote update

If the dryer has an older version, Home Assistant offers **R15**: use the **Install** button of **Dryer firmware** instead of the one in point 2. With R15 already installed, Home Assistant offers only newer versions. To test the path without waiting for one, **Reinstall dryer firmware** sends the same version again.

Stay next to the dryer, with the plug within reach and the chamber empty.

1. Dryer idle and cool (heater under 50 °C).
2. In Home Assistant, on the Elegoo-H1-HT device page, press **Reinstall dryer firmware**.
3. **Dryer firmware status** shows "Sending firmware to the dryer". It takes about 8 minutes; the installed firmware is not touched in this phase.
4. Then "Dryer is installing the firmware": the screen stays **dark for about 15 seconds**. Do not cut the power.
5. The dryer restarts and the status becomes "Dryer firmware updated".

Check after the restart:

- [ ] the screen really went dark and came back (the version is the same, so this is the proof it installed);
- [ ] **Settings > About** shows Beta 0.21-R15;
- [ ] UART, Allow remote start and profiles are still there;
- [ ] no cycle started and the heater is off.

Only after this test, rely on the remote update.

## Step 5: try the functions

Always next to the dryer, in this order:

1. A normal 50 °C cycle, started and stopped from Home Assistant.
2. **Print maintenance** for at least an hour: check that the spool does not soften.
3. A 90 °C cycle, without a spool. Do not go higher: at about 95 °C the heater's thermostat seems to cut. If you smell something or see parts deform, stop and unplug.
4. **Smart storage** last. It heats by itself, also when you are away: turn it on only if the previous tests went well. Look at the humidity the sensor shows with a dry spool and set a higher level.

## First trial on a real dryer

17 December 2026, R7 to R10 with a D1 Mini V4. These are short trials: they do not prove the dryer can run unattended.

| Test | Result |
| --- | --- |
| Installation from microSD | Worked with a 32 GB card; a 2 GB card was ignored |
| Data in Home Assistant | Temperatures, humidity, fan, lid and vents received |
| Start from Home Assistant | Worked, continuous cycle at 55 °C |
| Heating to 85 °C | First 6.5 minutes: heater at most 85.3 °C, chamber from 36 to 56 °C, humidity from 23% to 12.5%, no errors |
| Power from the 3.3 V | No spontaneous D1 Mini restart in about 30 minutes (three periods of 8, 9 and 14), also with the heater on |
| 100 °C target | Not reached: twice the heater got to about 95 °C and then fell, the first time down to 77 °C, with heat still requested. Its thermostat probably cuts: **stay at 90 °C or less** |
| Update over Wi-Fi from R7 to R8 | Worked in 8 minutes 20 seconds, without touching the dryer; settings kept. R9 and R10 were installed the same way |
| Fan at 100% | Drops to about 4500 rpm, against 6750 at 97–99%. Since R9, 100% is sent as 99%: about 7000 rpm during a cycle |
| 90 °C target, fan at 100% | 45 minutes without errors: chamber about 67 °C, humidity 9.8%, heater on 26% of the time |
| Vents at intervals, same settings | 76 minutes without errors, open 6 minutes every 30: chamber 68.0 °C on average, against 67.4 °C with the vents always open |
| **Wi-Fi module** page | Shows network, address and signal |
| Lost messages | About one in five, because of a bug in the D1 Mini configuration. Fixed: the loss every 5 seconds is gone, also on the dryer |

The chamber sensor sits in the air duct under the spool tray, before the heater: the air around the spool may be warmer than it shows. See [Temperature](../README.md#temperature).

Still to test: 30 minutes idle, print maintenance, smart storage and long cycles.

## Later updates

1. The new version is published on GitHub.
2. In **ESPHome**, press **Install** on the D1 Mini: the dryer firmware is inside the D1 Mini's firmware.
3. Dryer idle and cool.
4. In Home Assistant open **Dryer firmware** and press **Install**. It is also in the dashboard card.
5. Wait for "Dryer firmware updated" and check the version.

Nothing installs by itself and no cycle starts after an update.

## If something goes wrong

| What you see | What it means | What to do |
| --- | --- | --- |
| No data in Home Assistant | UART off or wires swapped | Check step 3, then CLK→D1 and DIO→D2 with the dryer unplugged. If the D1 Mini is not reachable at all, check 3V3 and GND |
| "Dryer offline, or its firmware is older than R6" | No firmware or link lost | Check About and **Dryer UART online** |
| D1 Mini or display restart by themselves | The 3.3 V drops during Wi-Fi peaks | Switch off, disconnect the D1 Mini and check capacitor and wires. If it goes on, use a separate supply with a UART isolator |
| **ESP invalid telemetry frames** grows every 5 seconds | D1 Mini version from before the fix | Reinstall the D1 Mini from ESPHome over Wi-Fi |
| "Allow remote start on the dryer touchscreen first" | Permission missing | Step 3, point 2 |
| "Dryer busy" | A cycle is open | Stop the cycle |
| "Dryer too hot or sensor fault" | Heater above 50 °C or sensor fault | Wait; if it stays cool, check the errors on the display |
| "stopped answering", "ended the transfer", "rejected the image" | Transfer failed, **firmware intact** | Try again; if it repeats, check wires and Wi-Fi |
| Power lost while sending | Firmware intact | Start again |
| Power lost during the 15 seconds | Installation half done | Power on again: it resumes by itself |
| "No telemetry after the restart" | It did not restart, or the link was lost | Wait 2 minutes and look at the display; if it is dead, recover from microSD |

**Cancel:** turn the **Dryer** card off while sending. Once installation has started it cannot be cancelled.

**Recovery from microSD:** repeat step 1 with this firmware, or with the factory v1.2.5 package. Always copy the files fresh, because the dryer may change them. Then redo step 3.
