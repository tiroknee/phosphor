#!/bin/bash
# Only run inside the disposable guest created by pi3.py.
set -euo pipefail
case " $(cat /proc/cmdline) " in
    *" phosphor.lab=pi3 "*) marker=PHOSPHOR-PI3; expected="Raspberry Pi 3 Model B" ;;
    *" phosphor.lab=zero2w "*) marker=PHOSPHOR-ZERO2W; expected="Raspberry Pi Zero 2 W" ;;
    *) exit 1 ;;
esac
exec >/dev/ttyAMA0 2>&1
trap 'echo "${marker}-FAIL" line "$LINENO"' ERR
echo "${marker}-START"
model=$(tr -d '\0' </proc/device-tree/model)
echo "$model"
uname -r -m
. /etc/os-release
echo "$PRETTY_NAME"
echo "CPUs $(nproc)"
free -m
df -h /
test "$model" = "$expected"
if [[ $marker == PHOSPHOR-ZERO2W ]]; then
    awk '/^MemTotal:/ {exit !($2 > 393216 && $2 <= 524288)}' /proc/meminfo
    test "$(grep -c 'CPU part.*0xd03' /proc/cpuinfo)" = 4
fi
test "$(uname -m)" = aarch64
test "$(nproc)" = 4
test "$VERSION_CODENAME" = trixie
test "$(cat /proc/1/comm)" = systemd
mkdir /var/tmp/phosphor
cd /var/tmp/phosphor
tar -mxf /boot/firmware/source.tar
echo "PHOSPHOR version $(cat VERSION)"
if [[ $marker == PHOSPHOR-ZERO2W ]]; then
    echo "Building optimized headless clock"
    g++ -std=c++17 -O2 -ffp-contract=off -Isrc/core lab/clock.cpp -o clock
    TZ=UTC ./clock
    free -m
fi
echo "Testing Python helpers and simulated installation"
PYTHONPATH=tests python3 -B -m unittest -v test_weather test_health test_install
echo "Building native ARM64 C++ tests"
make CXXFLAGS="-std=c++17 -O0 -Wall -Wextra" build/test
echo "Running renderer, controls and motion tests"
./build/test
echo "${marker}-PASS"
