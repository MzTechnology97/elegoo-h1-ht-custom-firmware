# Home Assistant and ESPHome integration

See [roadmap](ROADMAP.md), [UART protocol/setup](../esphome/README.md) and [GD32 remote update design](remote-firmware-update.md). Published baseline R3 (experimental, software tests passed). The GD32 update entity remains planned.

## Architecture and setup (R3)

The GD32 owns the drying state machine, heater regulation, fan, vent, rotation, watchdog and safety. ESPHome is a local native-API gateway; Home Assistant displays the actual state and sends validated requests. No MQTT or cloud service is required. ESP/HA outages do not stop an autonomous running cycle.

1. Install the matching fork GD32 SD package according to upstream instructions, only after hardware revision and safety checks. Enable UART in Settings > Experimental and restart.
2. Use D1 Mini (ESP8266) or ESP32-C3. In normal UART mode PA14/CLK is dryer TX to GPIO5 (D1 on D1 Mini); PA13/DIO is dryer RX from GPIO4 (D2). Use an appropriate galvanically isolated 3.3 V TTL interface and verified supply. Do not assume the header can supply ESP Wi-Fi peaks, or that its ground is isolated from mains. Program the ESP while disconnected from the dryer; avoid USB backfeed. RST is not required for UART.
3. Copy ONE board YAML (`esphome/elegoo-h1-ht-d1-mini.yaml` or `esphome/elegoo-h1-ht.yaml`) plus `h1ht-common.yaml` and `h1ht_protocol.h` to the ESPHome config directory (often /config/esphome). Keep both support files beside the device YAML. Do not register both board YAMLs for the same appliance name.
4. Configure private `secrets.yaml`: wifi_ssid, wifi_password, dryer_api_key (unique 32-byte base64), dryer_ota_password. Use ESPHome Device Builder in HA to validate, compile and install. Add the discovered ESPHome device in Settings > Devices & services. Do not expose native API, OTA or debug services to the public Internet.
5. Check UART online, protocol version, temperatures, RH and diagnostics before using commands. Enable Allow remote start locally; R3 stores this permission in the GD32 journal, so normal reboot, STOP and faults do not clear it. A firmware installation or factory reset may erase settings; verify permission after updating. Secure the spool before disabling its reminder if remote START is required. Leave lid detection and standard thermal limits enabled.

## Entity inventory (R2 published)

Names below are display names from the YAML; HA entity IDs depend on device naming and registry history. Do not assume IDs are identical on every install.

| Category | Entities |
| --- | --- |
| Temperature and moisture | Chamber temperature, Heater temperature, Chamber humidity, Dew point, Absolute humidity |
| Cycle | Dryer phase, Remaining time, Time at target, Fault code, Last command result |
| Live hardware | Fan speed, Fan duty, Heater active, Lid open, Exhaust closed, Inlet closed, Exhaust fault, Inlet fault |
| Connection and permission | Dryer UART online, Remote start ready, Local remote start permission, Dryer protocol version, WiFi RSSI, ESP uptime |
| UART diagnostics | ESP invalid telemetry frames, Dryer invalid command frames, Dryer dropped commands, Dryer UART overflow, Dryer UART TX abort |
| Controls | Start drying, Pause drying, Resume drying, Stop drying (buttons); Filament profile and Spool rotation (select); Profile index (number) |
| Program numbers | Target temperature (45–85 C, 5 C steps), Drying duration (30–5760 min, 30 min steps), Humidity target (0–99%), Humidity hold (30 min increments) |
| Hardware numbers | Manual fan duty (0–100%), Rotation speed (50–100%, 25% steps), Rotation runs per interval (1–5) |
| Energy | Nominal heater power for estimate (0 disables estimate), Estimated heater power, Estimated heater energy |

Setpoint values are read back from GD32, not accepted optimistically. Controls are generally available only on Home, idle/normal manual pause, subject to interlocks; fan and spool settings have specific restrictions. R2 STOP can preempt an outstanding request but does not clear thermal faults. A timeout is an unknown command outcome, not proof of failure; inspect actual state, no automatic retry.

### Atomic program action

Native API action example (check actual action name in HA Developer tools):

```yaml
action: esphome.elegoo_h1_ht_set_drying_program
data:
  temperature: 65
  minutes: 480
  humidity: 20
  hold_minutes: 60
```

This changes the program, not the running state. The hold must be less than the duration and is only valid for a nonzero RH target. Start is a separate guarded command.

### Dashboard and notifications

Use a dashboard with live sensors, program controls, status/permissions, command result, and a separate diagnostics section. Suggested HA automations: notify on transition to Finished, fault code nonzero, UART disconnect, or available updates once implemented. Avoid repeated notifications by detecting transitions. Do not automatically start after an ESP reconnect, fault, or software reset. Never infer a successful command from button press alone. Energy is estimated from PTC on-time and configured wattage; no measurement of whole appliance, resets on ESP reboot, excludes long gaps. HA history may retain past samples; use the energy dashboard only with these limitations understood.

## R3 behavior (published, experimental)

Permission is persistent; a fault still blocks unsafe commands. Spool rotation defaults Off after migration, factory defaults, STOP and completion. The Spool rotation enabled switch restores the remembered interval/continuous mode. Rotation mode stays separate from material selection. Per-material rotation preferences are not implemented yet. Recovery after genuine loss of power uses the saved timed cycle and remaining time, not the previous full program; manual pauses, fault, watchdog/software reset and non-stop mode are excluded. Keep idle startup Off for recovery-only operation. No network reconnect starts a cycle. Full emulator regression passed after a clean build; physical testing remains pending.

### Display economy (R3 published)

A persistent Display economy switch controls the backlight policy, not heater power. The same setting is accessible locally under Settings > Screen timeout. When enabled the screen stays dark during normal remote operation, temporarily wakes on touch for 30 seconds of inactivity, and wakes for the original safety/diagnostic conditions. Disable the switch to restore the normal configured timeout. The Display backlight active binary sensor reports actual commanded backlight state; Display economy available reports capability detection (both fields must be present in valid CRC telemetry). Old firmware rejects the new command at gateway level. No command is automatically sent on ESP reboot/reconnection.

The GD32 already controls PD13 backlight on/off. LCD controller logic and touch remain powered; no full panel power gating or brightness PWM is implemented. No measured current saving is claimed because the LED supply path is not yet verified.

## Planned native Climate entity

The climate component will mirror chamber temperature, GD32 target and actual heating activity; setpoint changes must call validated program commands without starting heat. Explicit start/stop and actual state remain authoritative. Do not use a generic ESPHome thermostat to directly control the PTC. Define state mapping, availability, fault handling and synchronization tests before implementation.

## Planned GD32 firmware Update entity

Two distinct update paths must remain visible:
- **ESPHome Firmware:** standard ESP OTA, compiled by owner in Home Assistant.
- **Dryer MCU Firmware:** proposed custom `h1ht_updater` external component, manually installed signed GD32 app only, no ESP recompilation for ordinary GD32 releases once the updater exists.

Expose installed/latest version, notes/release URL, install progress, update stage, blocked reason, last result, and recovery-needed diagnostic. No update entity exists in R2/R3. Check updates periodically (proposed 6 h) without automatic installation. Availability and compatibility must be derived from authenticated manifest and verified board ID. Installation requires locally authorized maintenance and confirmed safe idle/cooled state. Block drying/control while programming, including auto-start; prevent simultaneous ESP OTA or restart. If download fails, leave dryer unchanged; after destructive interruption, remain in safe recovery, require explicit retry with authenticated image. Do not resume a drying cycle after firmware update.

ESPHome proposed config (design, not working YAML until component exists):

```yaml
# Illustrative interface, not currently implemented
h1ht_updater:
  uart_id: dryer_uart
  swclk_pin: GPIO5
  swdio_pin: GPIO4
  reset_pin: GPIO14
  update_interval: 6h
  auto_update: false
  update:
    name: "Dryer MCU Firmware"
```

Use a dedicated programmer backend and exclusive hardware ownership, not two components driving the same pins. If ESP8266 resource/HTTPS/staging limits are exceeded, use an authenticated trusted LAN staging service or ESP32-C3; do not disable certificate/signature verification. Refer to the [full update design](remote-firmware-update.md) for hardware and release gates.

## Validation checklist

- [ ] Confirm power isolation/capacity, no USB backfeed, SWD/UART pin ownership.
- [ ] Verify both board configs in ESPHome; compile/install from HA for the installed board.
- [ ] Compare HA values against touchscreen; confirm no commands on reconnect, valid CRC/readback under Wi-Fi load.
- [ ] Confirm start safety gating, local/remote STOP, lid/fault behavior and timeout handling.
- [ ] Confirm R3 persistence, rotation and power-cut recovery on the appliance.
- [ ] Qualify updater on spare board with heater disconnected; only then supervised appliance trials.
