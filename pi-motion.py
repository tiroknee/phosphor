"""Read-only inventory and timed GPIO observations for the Pi 3."""
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path


def mirror_clues(root):
    # Never execute JavaScript or print whole config lines (may contain keys).
    for folder in (root / "modules").glob("*"):
        if re.fullmatch(r"MMM-[\w-]*(?:pir|motion|presence)[\w-]*", folder.name, re.I):
            print("Installed module", folder.name)
    config = root / "config/config.js"
    if not config.is_file():
        return
    print("MagicMirror config hints (may include disabled or unrelated settings)")
    try:
        lines = config.read_text(errors="replace").splitlines()
    except OSError:
        print("Cannot read config")
        return
    pattern = r"""(?i)\b(module|sensorPin|sensorState|pirPin|gpio|gpioPin|triggerMode)["']?\s*:\s*["']?(MMM-[\w-]*(?:pir|motion|presence)[\w-]*|\d{1,3}|LH|HL)\b"""
    for number, line in enumerate(lines, 1):
        if not line.lstrip().startswith(("//", "/*", "*")):
            for key, value in re.findall(pattern, line):
                print(f"  line {number} {key} = {value}")


def inventory():
    for root in (Path.home() / "MagicMirror", Path("/opt/MagicMirror"),
                 Path("/home/pi/MagicMirror")):
        if root.is_dir():
            print("Checking", root)
            mirror_clues(root)
    print("USB products and input devices")
    for pattern in ("bus/usb/devices/*/product", "class/input/input*/name"):
        for path in sorted(Path("/sys").glob(pattern)):
            try:
                print(path.parent.name, path.read_text().strip())
            except OSError:
                continue
    print("Possible sensor services and boot settings")
    for root, pattern in [("/etc/systemd/system", "*.service"),
                          (Path.home() / ".config/systemd/user", "*.service"),
                          ("/boot/firmware", "config.txt")]:
        for path in Path(root).glob(pattern):
            try:
                lines = path.read_text(errors="replace").splitlines()
            except OSError:
                continue
            for line in lines:
                if line.lstrip().startswith(("#", ";")):
                    continue
                if re.search(r"motion|gpio|\bpir\b|radar", line, re.I):
                    print(line if pattern == "config.txt" else path.name)
                    if pattern != "config.txt":
                        break
    if shutil.which("gpioinfo"):
        subprocess.run(["gpioinfo"])


def inputs():
    output = subprocess.check_output(["pinctrl", "get"], text=True)
    return {int(pin): level for pin, level in re.findall(
        r"^\s*(\d+):\s+ip\s+[^|\n]*\|\s*(hi|lo)\b", output, re.M)
        if int(pin) <= 27}


def observe(walk_away=False):
    if not shutil.which("pinctrl"):
        raise SystemExit("No pinctrl installed. GPIO observation skipped.")
    previous = inputs()
    if not previous:
        raise SystemExit("No readable header inputs found.")
    print("Initial BCM GPIO levels", previous)
    start = time.monotonic()
    transitions = {}
    phases = [(20, "Stay still"), (5, "Move across the sensor"),
                         (25, "Stay still"), (5, "Move across the sensor"),
                         (25, "Stay still")]
    if walk_away:
        phases = [(60, "Start a one-minute timer now and leave the room"),
                  (30, "Return, cross the sensor once and step out of view")]
    for seconds, cue in phases:
        print(f"{cue} for {seconds} seconds", flush=True)
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            current = inputs()
            for pin, level in current.items():
                if pin in previous and previous[pin] != level:
                    transitions[pin] = transitions.get(pin, 0) + 1
                    if walk_away or transitions[pin] <= 12:
                        print(f"{time.monotonic()-start:5.1f}s BCM {pin} {level}", flush=True)
            previous = current
            time.sleep(0.2)
    print("Observed change counts by BCM number", transitions or "none")
    print("Repeat to confirm. No changes do not rule out a sensor.")


if __name__ == "__main__":
    walk = "--walk-away" in sys.argv
    if not walk:
        inventory()
    try:
        observe(walk)
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"GPIO read failed: {error}")
