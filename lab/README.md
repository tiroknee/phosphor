# Offline Raspberry Pi test lab

Run from the PHOSPHOR checkout on an Apple Silicon Mac with APFS. Both [QEMU machines](https://www.qemu.org/docs/master/system/arm/raspi.html) emulate four Cortex-A53 cores and boot [Raspberry Pi OS Lite 64-bit](https://www.raspberrypi.com/software/operating-systems/) in a serial console.

## Run a test

```sh
brew install qemu dtc mtools xz
make lab-setup
make test-pi3     # Pi 3B, 1 GiB
make test-zero2w # Pi 3A+ with Zero 2 W device tree, 512 MiB
```

The first two steps prepare the Mac. Then choose either test target. The test target calls setup automatically if the image is missing. Setup verifies the pinned SHA-256 of the compressed image. The cache in `build/pi3/` occupies about 3.4 GiB, excluding Homebrew tools.

Each test starts with a fresh copy-on-write clone, expands its virtual SD card to 4 GiB and copies the guest script and project sources into its FAT partition. QEMU boots the supplied 64-bit kernel and selected device tree directly. The guest has no network adapter, shared host directory or forwarded ports. The physical Pi stays untouched.

Watch boot output from another terminal with `tail -f build/pi3/serial.log` or `tail -f build/pi3/zero2w.log`. Allow several minutes for software emulation. The test target requires a guest pass marker and exits on a test failure, kernel panic, unexpected QEMU exit or a 30-minute timeout. The runner stops QEMU and discards the clone when the test finishes. The last serial log stays on the Mac.

## Zero 2 W approximation

QEMU 11.1.4 has no dedicated Zero 2 W machine. The original `raspi0` uses a different CPU. We use `raspi3ap` for its matching core type, core count and RAM. The model name comes from the Zero 2 W device tree. The guest also checks the CPU part numbers and Linux-visible memory after reservations.

The Zero 2 W run builds an optimized headless clock and advances the Lake noon preview through a simulated minute each of clear weather and storm. The controller schedules redraws without sleeping. Mean and maximum times cover CPU work per redraw in the emulator, including the first frame. Peak resident memory covers the clock process since launch and excludes SDL, display buffers and helper processes. QEMU timing depends on the host and cannot establish physical frame rate or latency.

## Coverage

- Check the selected model, architecture, core count, Trixie and systemd inside the guest.
- Run Python weather and monitoring tests, plus installer simulations in temporary directories.
- Compile the C++ test executable inside the guest and run rendering, keyboard, preferences and simulated motion tests.

The offline run skips calendar and photo packages that require downloads. It does not install the live service or launch the SDL display. The guest uses a special systemd boot target. Normal startup, GPU rendering, HDMI sleep, GPIO wiring, thermal behavior and frame rate still need physical validation.

## Boot differences

QEMU bypasses the Pi firmware. The runner routes the PL011 UART to the serial console and disables Bluetooth on that UART. It disables the emulated board watchdog in the temporary device tree because it resets the guest during systemd startup. The PHOSPHOR service watchdog and production files remain unchanged. The virtual board cannot reliably power off with this change, so the host stops the disposable VM after reading the test result.

If the test fails, check the first error after `PHOSPHOR-PI3-START` or `PHOSPHOR-ZERO2W-START`. If that marker is missing, inspect the boot log. Messages about the secondary MMC controller and GPIO can occur before the test starts. The model and kernel are pinned in `lab/pi3.py`. Recheck the disk partition layout and device tree when changing the image.
