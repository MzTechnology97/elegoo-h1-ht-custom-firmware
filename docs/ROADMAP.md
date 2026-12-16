# MzTechnology97 fork — development roadmap

Status: 2026-12-16. Target: ELEGOO H1 HT, SPA001-MB V1.2, GD32F303VET6; ESP8266 Wemos D1 Mini preferred for the first installation, ESP32-C3 also supported. This is an experimental fork, not a safety-certified product.

## Status and source of truth

- **Published:** code committed to `feature/esphome-remote`; not a stable appliance release.
- **WIP:** local changes or partial implementation; not ready to install.
- **Planned:** specification only.
- **Validated:** distinguish unit tests, emulator, YAML validation, build and real hardware tests. No physical end-to-end remote control or updater validation has yet been reported.
- Upstream Beta 0.21 is the base. Keep upstream attribution and MIT license. Do not confuse upstream releases with fork builds.

## Milestones

| Revision | Scope | Status |
| --- | --- | --- |
| R1 | CRC UART telemetry/control, ESPHome native API, ESP32-C3 and D1 Mini | Published: e07114b, 81861b5 |
| R2 | Protocol 2, stop priority, local permission, atomic programs, fan/rotation parameters, humidity/energy/diagnostics, common YAML | Published: 1ed8c3a |
| R3 | Persistent permission, rotation off by default, independent switch, interrupted cycle recovery, display economy | Published; clean build, unit and emulator tests passed; physical validation pending |
| R4 | Climate, named profile management, black box, diagnostics/energy refinements | Planned |
| R5 | Adaptive drying, bounded maintenance mode, scheduling and notifications | Planned |
| R6 | GD32 remote update through ESPHome/SWD, signed releases and recovery | Planned; design documented; can be developed in parallel after safety prerequisites |
| R7 | PrintBuddy integration and optional advanced workflows | Planned |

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

## R4 — richer Home Assistant and diagnostics (planned)

- [ ] Native Climate entity representing dryer setpoint, actual temperature and activity; no independent heating loop, no implicit start from setpoint change, explicit guarded start/stop.
- [ ] List/create/edit/delete named profiles over UART; stable slot IDs, bounded names, atomic updates, validated ranges, no editing active cycle unexpectedly. Optional per-material rotation preferences must never bypass global enable.
- [ ] Firmware black box: bounded event ring, sequence/uptime/reset reason, fault snapshots, remote command outcomes, cycle start/end/recovery, deduplication. Reuse existing fault journal; budget flash endurance. Read paginated events via ESPHome.
- [ ] Runtime counters: heater, fan, spool motor, vents; reset/recovery counts; expose diagnostics and fault notifications in HA.
- [ ] Improve energy estimate persistence and reset handling; distinguish estimate from measured power, optional external power meter.
- [ ] Improve stale entity handling and protocol capabilities/version reporting; robust command IDs across reconnects, explicit acknowledgement semantics.

## R5 — drying modes (planned)

- [ ] Adaptive drying: use RH/absolute humidity/dew-point trends and temperature qualification, minimum and maximum material-specific exposure, sensor validity, ventilation state; air readings are not direct spool moisture measurement.
- [ ] Bounded maintenance mode: lower temperature, humidity hysteresis, maximum on-time/total duration, safe lid/sensor/fan behavior, explicit opt-in; no indefinite experimental heating.
- [ ] HA notifications and scheduled/preheat workflows with local authorization; no start on mere reconnection. Validate separately before enabling unattended automation.

## R6 — GD32 update (planned, no flasher installed)

See [remote update feasibility](remote-firmware-update.md) and [Home Assistant integration](home-assistant.md).

- [ ] R6.0 hardware proof: NRST open-drain, correct bidirectional SWD isolation, GPIO ownership, reset/halt output state, target ID and flash geometry; first with heater physically disconnected.
- [ ] R6.1 programmer: read-only connect-under-reset, allowed address bounds, readback; test with spare board and recovery via original SD loader. No mass erase or automatic option-byte changes.
- [ ] R6.2 release pipeline: raw app BIN and SD ZIP separately, version/build metadata, board ID, length/base/hash, signed manifest; CI tests and explicit release approval.
- [ ] R6.3 ESPHome external component: download/staging, authenticated manifest verification, resource checks, exclusive UART/SWD/reset ownership, safe maintenance handshake, retry/recovery state machine.
- [ ] R6.4 HA Update entity: separate ESP and dryer updates, installed/latest version, release notes, manual install, progress, blocked reason, result and explicit recovery action.
- [ ] R6.5 fault injection: network interruption, power loss during staging/erase/write/verify, corrupt image, wrong board/signature, ESP reboot, insufficient flash/RAM; independent safe outputs and preserved journal/loader verified.
- [ ] R6.6 supervised hardware qualification, documented recovery and migration procedure; retain SD fallback. Never auto-install or auto-start heat after update.

## R7 — PrintBuddy (planned)

- [ ] Expose stable dryer state to PrintBuddy, map materials and readiness, notifications, user-approved programs.
- [ ] Optional local integration/API; keep GD32 safety autonomous and avoid creating a second source of truth for control.
- [ ] Consider upstream contributions where appropriate.

## Development and release rules

Build GD32 on the Windows development PC/WSL, run `make test package`, run Unicorn hardware tests with matching ELF/nm, and validate both ESPHome YAML configurations. The owner compiles/flashes ESPHome from Home Assistant Device Builder; do not generate ESP binaries unless explicitly requested. Use dummy secrets only for validation; never commit Wi-Fi/API/OTA secrets or signing keys. Publish changes on the feature branch until reviewed. A passing build is not hardware qualification. No flash or appliance operation as part of documentation updates.
