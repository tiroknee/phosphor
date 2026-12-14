# Raspberry Pi 3B test lab

Run from the PHOSPHOR checkout on an Apple Silicon Mac with APFS. The lab uses [QEMU’s Raspberry Pi 3B machine](https://www.qemu.org/docs/master/system/arm/raspi.html), four emulated Cortex-A53 cores and 1 GiB of RAM. It boots [Raspberry Pi OS Lite 64-bit](https://www.raspberrypi.com/software/operating-systems/) in a serial console.

## Run a test

```sh
brew install qemu dtc mtools xz
make lab-setup
make test-pi3
```

The first two steps prepare the Mac. Subsequent runs need only `make test-pi3`. The test target calls setup automatically if the image is missing. Setup verifies the pinned SHA-256 of the compressed image. The cache in `build/pi3/` occupies about 3.4 GiB, excluding Homebrew tools.

Each test starts with a fresh copy-on-write clone, expands its virtual SD card to 4 GiB and copies the guest script and project sources into its FAT partition. QEMU boots the supplied 64-bit kernel and Pi 3B device tree directly. The guest has no network adapter, shared host directory or forwarded ports. The physical Pi stays untouched.

Watch boot output from another terminal with `tail -f build/pi3/serial.log`. Allow several minutes for software emulation. The test target requires a guest pass marker and exits on a test failure, kernel panic, unexpected QEMU exit or a 30-minute timeout. The runner stops QEMU and discards the clone when the test finishes. The last serial log stays on the Mac.

## Coverage

- Check the Pi 3B model, architecture, core count, Trixie and systemd inside the guest.
- Run Python weather and monitoring tests, plus installer simulations in temporary directories.
- Compile the C++ test executable inside the guest and run rendering, keyboard, preferences and simulated motion tests.

The offline run skips calendar and photo packages that require downloads. It does not install the live service or launch the SDL display. The guest uses a special systemd boot target. Normal startup, GPU rendering, HDMI sleep, GPIO wiring, thermal behavior and frame rate still need physical validation.

## Boot differences

QEMU bypasses the Pi firmware. The runner routes the PL011 UART to the serial console and disables Bluetooth on that UART. It disables the emulated board watchdog in the temporary device tree because it resets the guest during systemd startup. The PHOSPHOR service watchdog and production files remain unchanged. The virtual board cannot reliably power off with this change, so the host stops the disposable VM after reading the test result.

If the test fails, check the first error after `PHOSPHOR-PI3-START`. If that marker is missing, inspect the boot log. Messages about the secondary MMC controller and GPIO can occur before the test starts. The model and kernel are pinned in `lab/pi3.py`. Recheck the disk partition layout and device tree when changing the image.
