#!/usr/bin/env python3
"""Run h1ht-common.yaml as a host program against the dryer firmware in Unicorn.

Linux only. Needs ESPHome, Unicorn and the ARM nm: python3 gateway_test.py ../firmware/build/h1ht-beta-0.21.bin
The serial link takes real time and is half duplex, because the ESP8266 software UART cannot receive while it sends.
"""
import argparse
import os
import pty
import re
import subprocess
import sys
import time
import tty
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "firmware"))
import hardware_test  # noqa: E402

BYTES_PER_SECOND = 960
RUN_SECONDS = 58

HEAD = """esphome:
  name: h1ht-gateway-test
  on_boot:
    - lambda: App.set_loop_interval(1);
host:
logger:
  level: INFO
external_components:
  - source: {type: local, path: COMPONENTS}
packages:
  common: !include common.yaml
globals:
  - {id: step, type: int, restore_value: false, initial_value: '0'}
  - {id: at, type: uint32_t, restore_value: false, initial_value: '0'}
interval:
  - interval: 100ms
    then:
      - lambda: |-
          auto *c = id(dryer_climate);
          auto heat = [&](climate::ClimateMode mode) { auto call = c->make_call(); call.set_mode(mode); call.perform(); };
          auto temperature = [&](float value) { auto call = c->make_call(); call.set_target_temperature(value); call.perform(); };
          auto preset = [&](const char *value) { auto call = c->make_call(); call.set_preset(value); call.perform(); };
          // Act while the dryer is sending its next line: the worst moment for a command.
          if (millis() - id(last_rx) < 500) return;
          if (!id(dryer_link).state || millis() - id(at) < 3000 || id(pending_id) || id(step) > 12) return;
          if (id(step) == 11 && !id(vent_interval).state) return;  // The dryer must report the new setting.
          ESP_LOGI("test", "step %d: %s|%s|%.0f|%s|%s|", id(step), id(phase).state.c_str(), id(dryer_mode).state.c_str(),
                   c->target_temperature, id(command_result).state.c_str(), c->get_custom_preset().str().c_str());
          id(at) = millis();
          switch (id(step)++) {
            case 0: { auto call = c->make_call(); call.set_target_temperature(95); call.set_mode(climate::CLIMATE_MODE_HEAT); call.perform(); } break;
            case 1: heat(climate::CLIMATE_MODE_HEAT); break;
            case 2: temperature(70); break;
            case 3: id(send_command).execute("STOP", 0); break;
            case 4: preset("Non-stop"); break;
            case 5: heat(climate::CLIMATE_MODE_HEAT); break;
            case 6: preset("Print maintenance"); break;
            case 7: temperature(60); break;
            case 8: { auto call = id(storage_humidity).make_call(); call.set_option("35%"); call.perform(); } break;
            case 9: heat(climate::CLIMATE_MODE_OFF); break;
            case 10: id(vent_interval).turn_on(); break;
            case 11: preset("Timed"); break;  // Turns smart storage off, then non-stop.
          }
"""

EXPECTED = [
    "Idle|Timed|65||Timed|",
    "Idle|Timed|95|OK|Timed|",  # A new temperature never starts heat.
    "Drying|Timed|95|OK|Timed|",
    "Drying|Timed|70|OK|Timed|",
    "Idle|Timed|70|OK|Timed|",
    "Idle|Non-stop|70|OK|Non-stop|",
    "Drying|Non-stop|70|OK|Non-stop|",
    "Drying|Print maintenance|55|OK|Print maintenance|",
    "Drying|Print maintenance|60|OK|Print maintenance|",
    "Drying|Print maintenance|60|OK|Print maintenance|",
    "Idle|Timed|70|OK|Smart storage|",  # Off with smart storage on.
    "Idle|Timed|70|OK|Smart storage|",
    "Idle|Timed|70|OK|Timed|",
]


def replace(text, pattern, new):
    text, count = re.subn(pattern, new, text, flags=re.M | re.S)
    assert count == 1, (pattern, count)
    return text


def build_gateway(folder, port):
    """Only the network parts and the pins differ from the configuration the ESP runs."""
    text = (HERE / "h1ht-common.yaml").read_text(encoding="utf-8")
    for name in ("esphome", "logger", "api", "ota", "wifi"):
        text = replace(text, rf"^{name}:.*?(?=^[a-z]\w*:)", "")
    text = replace(text, r"^  tx_pin: GPIO4\n  rx_pin: GPIO5\n", f"  port: {port}\n")
    text = replace(text, r"^          const bool wifi = .*?(?=          const auto frame)",
                   '          uint32_t ip = 0xc0a864c8; int rssi = 61; const char *name = "Test network";\n')
    text = replace(text, r"api::global_api_server->is_connected\(\)", "true")
    text = replace(text, r"^  - platform: wifi_signal\n.*?(?=^  - platform|^[a-z])", "")
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "common.yaml").write_text(text, encoding="utf-8")
    (folder / "gateway.yaml").write_text(HEAD.replace("COMPONENTS", str(HERE / "components")), encoding="utf-8")
    subprocess.run(["esphome", "compile", "gateway.yaml"], cwd=folder, check=True, stdout=subprocess.DEVNULL)
    return next(path for path in folder.rglob("program") if path.is_file())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--nm", default="arm-none-eabi-nm")
    parser.add_argument("--build", type=Path, default=Path.home() / ".cache" / "h1ht-gateway-test")
    args = parser.parse_args()

    master, slave = pty.openpty()
    tty.setraw(slave)
    tty.setraw(master)
    os.set_blocking(master, False)
    port = Path("/tmp/h1ht-gateway-serial")  # ESPHome accepts only a path with one folder.
    port.unlink(missing_ok=True)
    port.symlink_to(os.ttyname(slave))
    program = build_gateway(args.build, port)
    received, damaged = 0, {"status": 0, "command": 0}

    def link_script(link):
        nonlocal received
        board = link.board
        started, first_tick = time.time(), board.read(board.ticks)
        esp_sends_until, sending, line, line_ends = 0, "command", None, 0
        while time.time() - started < RUN_SECONDS:
            ahead = (board.read(board.ticks) - first_tick) / 1000 - (time.time() - started)
            if ahead > 0.002:
                time.sleep(ahead)
            now = time.time()
            try:
                data = os.read(master, 64)
            except BlockingIOError:
                data = b""
            if data:
                sending = "status" if b"$" in data else "command" if b"@" in data else sending
                esp_sends_until = max(now, esp_sends_until) + len(data) / BYTES_PER_SECOND
                link.send(data)
            if line is None:
                length = board.read(link.tx_length)
                if length:
                    line = bytes(board.cpu.mem_read(link.tx, length))
                    line_ends, collision = now + length / BYTES_PER_SECOND, None
            if line is not None:
                if now < esp_sends_until:
                    collision = collision or sending
                if now >= line_ends:
                    received += 1
                    if collision:
                        damaged[collision] += 1
                    os.write(master, line[:40] + b"?" + line[41:] if collision else line)
                    board.write(link.tx_length, 0)
                    line = None
            yield

    with open(args.build / "gateway.log", "w+", encoding="utf-8") as log:
        gateway = subprocess.Popen([str(program)], stdout=log, stderr=subprocess.STDOUT)
        try:
            board = hardware_test.Board(args.image, args.nm)
            board.heat_enabled_by_test = True
            board.cut_heating_after = 10**9
            hardware_test.running_application(board, link_script, timeout=3_000_000_000)
        finally:
            gateway.terminate()
            gateway.wait()
        log.seek(0)
        steps = re.findall(r"step \d+: (.*\|)", log.read())

    print(f"{received} telemetry lines, damaged while the gateway sent: {damaged}")
    for step in steps:
        print(" ", step)
    assert steps == EXPECTED
    assert received > 40
    # Only STOP is sent at once, so each of the two may cost one telemetry line.
    assert damaged["status"] == 0 and damaged["command"] <= 2


if __name__ == "__main__":
    main()
