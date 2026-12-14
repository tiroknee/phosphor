#!/bin/bash
# Only run inside the disposable guest created by pi3.py.
set -euo pipefail
grep -q 'phosphor.lab=pi3' /proc/cmdline || exit 1
exec >/dev/ttyAMA0 2>&1
trap 'echo PHOSPHOR-PI3-FAIL line "$LINENO"' ERR
echo "PHOSPHOR-PI3-START"
model=$(tr -d '\0' </proc/device-tree/model)
echo "$model"
uname -r -m
. /etc/os-release
echo "$PRETTY_NAME"
echo "CPUs $(nproc)"
free -m
df -h /
test "$model" = "Raspberry Pi 3 Model B"
test "$(uname -m)" = aarch64
test "$(nproc)" = 4
test "$VERSION_CODENAME" = trixie
test "$(cat /proc/1/comm)" = systemd
mkdir /var/tmp/phosphor
cd /var/tmp/phosphor
tar -mxf /boot/firmware/source.tar
echo "PHOSPHOR version $(cat VERSION)"
echo "Testing Python helpers and simulated installation"
PYTHONPATH=tests python3 -B -m unittest -v test_weather test_health test_install
echo "Building native ARM64 C++ tests"
make CXXFLAGS="-std=c++17 -O0 -Wall -Wextra" build/test
echo "Running renderer, controls and motion tests"
./build/test
echo "PHOSPHOR-PI3-PASS"
