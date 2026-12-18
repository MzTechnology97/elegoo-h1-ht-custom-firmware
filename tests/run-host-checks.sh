#!/usr/bin/env bash
# Host-only checks: no cross compiler, connected appliance, ESP firmware or flashing.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
make -C firmware test BUILD="$tmp/firmware"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wconversion -Werror \
  tests/gateway-protocol.test.cpp -o "$tmp/gateway-protocol-test"
"$tmp/gateway-protocol-test"
python3 -m unittest discover -s tests -p test_ota_image.py -v
node --test tests/card-render.test.cjs
python3 -m compileall -q firmware esphome
