"""Run a disposable Raspberry Pi guest from a pinned Pi OS Lite image."""
import argparse
import fcntl
import gzip
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / "build/pi3"
URL = ("https://downloads.raspberrypi.com/raspios_lite_arm64/images/"
       "raspios_lite_arm64-2026-12-11/2026-12-11-raspios-trixie-arm64-lite.img.xz")
SHA256 = "90ecad90745ae6eaaed5d3ae1641496ad076d77a9117a752ed98afbbd6ad92d4"
DISK = CACHE / "os.img"
BOARDS = {
    "pi3": ("raspi3b", "bcm2710-rpi-3-b.dtb", "serial.log"),
    "zero2w": ("raspi3ap", "bcm2710-rpi-zero-2-w.dtb", "zero2w.log"),
}
SIZE = 4 << 30


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def digest(path):
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024*1024), b""):
            sha.update(block)
    return sha.hexdigest()


def setup():
    archive = CACHE / "os.img.xz"
    if not archive.is_file():
        partial = archive.with_suffix(".partial")
        run("curl", "-fL", "--retry", "3", "-o", partial, URL)
        if digest(partial) != SHA256:
            raise RuntimeError("Downloaded image failed SHA-256 verification")
        partial.replace(archive)
    elif digest(archive) != SHA256:
        raise RuntimeError(f"Unexpected checksum for {archive}")
    stamp = CACHE / "base.sha256"
    if not (DISK.is_file() and stamp.is_file() and stamp.read_text() == digest(DISK)):
        tmp = CACHE / "base.partial"
        with tmp.open("wb") as output:
            run("xz", "-dc", archive, stdout=output)
        tmp.replace(DISK)
        stamp.write_text(digest(DISK))
    print("Verified Pi OS Lite arm64 base", flush=True)


def prepare(work, dtb):
    # Never mount the guest filesystem on the host. Only edit the disposable clone.
    disk = work / "sd.img"
    if sys.platform == "darwin":
        run("cp", "-c", DISK, disk)
    else:
        run("cp", "--reflink=auto", DISK, disk)
    with disk.open("r+b") as stream:
        mbr = stream.read(512)
        boot, length = struct.unpack_from("<II", mbr, 454)
        root = struct.unpack_from("<I", mbr, 470)[0]
        if (mbr[510:] != b"\x55\xaa" or mbr[450] != 12 or mbr[466] != 131 or
                not 0 < boot < boot+length <= root < SIZE//512 or DISK.stat().st_size > SIZE):
            raise RuntimeError("Unexpected Pi partition layout")
        stream.truncate(SIZE)
        stream.seek(474)
        stream.write(struct.pack("<I", SIZE//512-root))
    fat = f"sd.img@@{512*boot}"
    run("mcopy", "-i", fat, "::kernel8.img", "::"+dtb, ".", cwd=work)
    with gzip.open(work / "kernel8.img") as kernel, (work / "Image").open("wb") as out:
        shutil.copyfileobj(kernel, out)
    uart = "/soc/serial@7e201000"
    for node, key, value in [(uart+"/bluetooth", "status", "disabled"),
                             ("/aliases", "serial0", uart),
                             ("/aliases", "serial1", "/soc/serial@7e215040"),
                             ("/soc/watchdog@7e100000", "status", "disabled")]:
        run("fdtput", "-t", "s", work / dtb, node, key, value)
    run("fdtput", "-d", work / dtb, uart, "skip-init")
    with tarfile.open(work / "source.tar", "w") as tar:
        for name in ("Makefile", "VERSION", "lab/clock.cpp", "requirements-calendar.in",
                     "phosphor.service", "phosphor-health.service", "phosphor-health.timer",
                     "install.py", "agenda.py", "photos.py", "health.py", "weather.py",
                     *sorted(p.relative_to(ROOT) for folder in ("src/core", "src/native", "tests")
                             for p in (ROOT / folder).iterdir() if p.suffix in (".hpp", ".cpp", ".py"))):
            src = ROOT / name
            if src.is_symlink() or not src.is_file():
                raise RuntimeError(f"Expected regular source file: {name}")
            tar.add(src, arcname=name, recursive=False)
    run("mcopy", "-i", fat, ROOT / "lab/guest.sh", "source.tar", "::", cwd=work)


def boot(work, profile):
    machine, dtb, logfile = BOARDS[profile]
    marker = "PHOSPHOR-" + profile.upper()
    cmdline = (
        "console=ttyAMA0,115200 root=/dev/mmcblk0p2 rootfstype=ext4 rw rootwait "
        f"8250.nr_uarts=0 phosphor.lab={profile} systemd.show_status=1 "
        "systemd.mask=rpi-resize.service systemd.mask=dev-zram0.swap "
        "systemd.mask=NetworkManager-wait-online.service "
        "systemd.mask=systemd-networkd-wait-online.service "
        "systemd.run=\"/bin/bash /boot/firmware/guest.sh\" "
        "systemd.unit=kernel-command-line.target")
    command = ["qemu-system-aarch64", "-M", machine, "-kernel", "Image", "-dtb", dtb,
               "-drive", "file=sd.img,if=sd,format=raw", "-display", "none",
               "-serial", "stdio", "-monitor", "none", "-net", "none", "-no-reboot",
               "-append", cmdline]
    log = CACHE / logfile
    print(f"Booting {profile} via {machine}. Serial output: {log}", flush=True)
    with log.open("wb") as output, subprocess.Popen(command, cwd=work, stdin=subprocess.DEVNULL,
            stdout=output, stderr=subprocess.STDOUT) as process:
        try:
            deadline = time.monotonic() + 1800
            with log.open("rb") as stream:
                showing = False
                while time.monotonic() < deadline:
                    line = stream.readline()
                    if not line:
                        if process.poll() is not None:
                            break
                        time.sleep(0.25)
                        continue
                    if not line.endswith(b"\n") and process.poll() is None:
                        stream.seek(-len(line), 1)
                        time.sleep(0.25)
                        continue
                    text = line.decode(errors="replace").strip()
                    if text == marker + "-START":
                        showing = True
                    if showing:
                        print(text, flush=True)
                    if showing and text == marker + "-PASS":
                        return
                    if marker + "-FAIL" in text or "Kernel panic" in text:
                        break
            raise RuntimeError(f"Guest tests failed or timed out. Inspect {log}")
        finally:
            # The board power controller is disabled. Never reuse this disk.
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(8)
                except subprocess.TimeoutExpired:
                    process.kill()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["setup", "test"])
    parser.add_argument("--profile", choices=BOARDS, default="pi3")
    args = parser.parse_args()
    for tool in ("qemu-system-aarch64", "mcopy", "fdtput", "xz", "curl"):
        if not shutil.which(tool):
            sys.exit(f"Missing {tool}. On macOS run brew install qemu dtc mtools xz")
    os.umask(0o077)
    CACHE.mkdir(parents=True, exist_ok=True)
    with (CACHE / "lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        setup()
        if args.action == "test":
            with tempfile.TemporaryDirectory(dir=CACHE) as work:
                prepare(Path(work), BOARDS[args.profile][1])
                boot(Path(work), args.profile)


if __name__ == "__main__":
    main()
