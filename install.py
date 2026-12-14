#!/usr/bin/env python3
"""Install, roll back or remove PHOSPHOR for the current Raspberry Pi user."""
import argparse
import fcntl
import getpass
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time

SOURCE = Path(__file__).resolve().parent
HOME = Path.home()
ROOT = HOME / ".local/share/phosphor"
UNITS = HOME / ".config/systemd/user"
APP = "phosphor.service"
TIMER = "phosphor-health.timer"
SAMPLER = "phosphor-health.service"
FILES = (APP, TIMER, SAMPLER)
MARK = "# Managed by PHOSPHOR install.py\n"
# Exact stock unit from the 0.6 merge (4da4900), also used by 0.7 and 0.8.
LEGACY_SHA256 = "b4b4a6cfc3a96c09d3425c6a29c675cd5e5d8bfd8a8fae91197b2e94fa8c8154"
PACKAGES = ("build-essential", "pkg-config", "libsdl3-dev", "libdrm-dev",
            "libsystemd-dev", "python3-venv", "ca-certificates", "tzdata")


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def ctl(*args):
    run("systemctl", "--user", *args)


def query(*args):
    return subprocess.check_output(["systemctl", "--user", *args], text=True).strip()


def check_host():
    if platform.system() != "Linux" or os.geteuid() == 0:
        raise RuntimeError("Run as the display user on Raspberry Pi OS, without sudo.")
    if Path(os.environ.get("XDG_CONFIG_HOME") or HOME / ".config") != HOME / ".config":
        raise RuntimeError("Automatic setup requires the default ~/.config directory.")
    query("show", "-p", "Version", "--value")


def build():
    missing = []
    for package in PACKAGES:
        status = subprocess.run(["dpkg-query", "-W", "-f=${Status}", package],
                                capture_output=True, text=True)
        if status.stdout != "install ok installed":
            missing.append(package)
    if missing:
        run("sudo", "apt-get", "update")
        run("sudo", "apt-get", "install", "-y", *missing)
    run("pkg-config", "--exists", "sdl3", "libdrm", "libsystemd")
    release = Path(tempfile.mkdtemp(prefix="release-", dir=ROOT))
    try:
        for name in ("VERSION", "Makefile", "requirements-calendar.in",
                     "weather.py", "agenda.py", "health.py", "photos.py"):
            shutil.copyfile(SOURCE / name, release / name)
        for folder in ("src/core", "src/native"):
            (release / folder).mkdir(parents=True)
            for src in (SOURCE / folder).iterdir():
                if src.suffix in (".hpp", ".cpp"):
                    shutil.copyfile(src, release / folder / src.name)
        run("make", "build/phosphor", "calendar", "photos", cwd=release)
        for name in FILES:
            unit = (SOURCE / name).read_text().replace("%h/phosphor", "%h/.local/share/phosphor/" + release.name)
            (release / name).write_text(MARK + f"# {release.name}\n" + unit)
        run("systemd-analyze", "--user", "verify", *(release / name for name in FILES))
        (release / ".installed").write_text(MARK)
        return release
    except BaseException:
        shutil.rmtree(release)
        raise


def prune(*states):
    # Only our marked release directories can be retired. Never follow a link.
    keep = " ".join(state["files"].get(APP, "") for state in states)
    for path in ROOT.glob("release-*"):
        if path.is_symlink() or not path.is_dir() or path.name in keep:
            continue
        marker = path / ".installed"
        if marker.is_file() and marker.read_text() == MARK:
            shutil.rmtree(path)


def release_folder(text):
    return next((p for p in ROOT.glob("release-*")
                 if text.startswith(MARK + f"# {p.name}\n") and not p.is_symlink()), None)


def published_version(state):
    # Recheck the actual installed units, including for saved pre-policy snapshots.
    files = state.get("files", {})
    folder = release_folder(files.get(APP, ""))
    if not folder or set(files) != set(FILES):
        return None
    try:
        if any((folder / name).read_text() != files[name] for name in FILES):
            return None
        version = (folder / "VERSION").read_text().strip()
    except (OSError, UnicodeError):
        return None
    if re.fullmatch(r"[1-9][0-9]*\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)", version):
        return tuple(map(int, version.split(".")))
    return None


def rollback_candidate(previous, current):
    version = published_version(previous)
    if version is None:
        return False
    running = published_version(current)
    return running is None or version < running


def snapshot():
    files, enabled, active = {}, [], []
    for name in FILES:
        path = UNITS / name
        if path.is_symlink() or (UNITS / (name + ".d")).exists():
            raise RuntimeError(f"Review custom unit or override first: {name}")
        try:
            fragment = query("show", name, "-p", "FragmentPath", "--value")
        except subprocess.CalledProcessError as exc:
            if exc.returncode == 4 and not path.exists():
                continue
            raise
        if fragment and Path(fragment) != path:
            raise RuntimeError(f"Unexpected service location: {fragment}")
        if not path.exists():
            continue
        text = path.read_text()
        if text.startswith(MARK):
            folder = release_folder(text)
            if not folder or not (folder / name).is_file():
                raise RuntimeError(f"Missing installed release for {name}")
            if text != (folder / name).read_text():
                raise RuntimeError(f"Review modified unit first: {path}")
        elif text != (SOURCE / name).read_text():
            if name != APP or hashlib.sha256(text.encode()).hexdigest() != LEGACY_SHA256:
                raise RuntimeError(f"Refusing to overwrite a modified unit: {path}")
        files[name] = text
        if name != SAMPLER:
            if query("show", name, "-p", "UnitFileState", "--value") == "enabled":
                enabled.append(name)
            if query("show", name, "-p", "ActiveState", "--value") in ("active", "activating"):
                active.append(name)
    return dict(files=files, enabled=enabled, active=active)


def write(path, text):
    tmp = path.with_suffix(path.suffix + ".new")
    tmp.write_text(text)
    tmp.replace(path)


def apply(state):
    UNITS.mkdir(parents=True, exist_ok=True)
    for name in (TIMER, SAMPLER, APP):
        if (UNITS / name).exists():
            ctl("stop", name)
            if name != SAMPLER:
                ctl("disable", name)
    for name in FILES:
        if name in state["files"]:
            write(UNITS / name, state["files"][name])
        else:
            (UNITS / name).unlink(missing_ok=True)
    ctl("daemon-reload")
    for name in state["enabled"]:
        ctl("enable", name)
    for name in state["active"]:
        ctl("start", name)


def verify(timer_active=True):
    # A service can have a nonzero initial timestamp before its first frame.
    # Observe two advances from the same process within the 30-second watchdog.
    def field(name):
        return query("show", APP, "-p", name, "--value")

    pid = field("MainPID")
    last = int(field("WatchdogTimestampMonotonic") or 0)
    advances = 0
    for _ in range(26):
        time.sleep(1)
        beat = int(field("WatchdogTimestampMonotonic") or 0)
        if not pid.isdigit() or int(pid) == 0 or field("MainPID") != pid:
            raise RuntimeError("Display process changed during the startup heartbeat check.")
        if beat > last:
            last = beat
            advances += 1
            if advances == 2:
                break
    else:
        raise RuntimeError("Display failed its startup heartbeat check.")
    ctl("is-active", "--quiet", APP)
    if timer_active:
        ctl("is-active", "--quiet", TIMER)
        ctl("start", SAMPLER)


def change(action):
    previous = ROOT / "previous.json"
    recovery = ROOT / "recovery.json"
    if action == "recover":
        if not recovery.exists():
            raise RuntimeError("No interrupted installation found.")
        apply(json.loads(recovery.read_text()))
        recovery.unlink()
        print("Restored the pre-installation service configuration.")
        return
    if recovery.exists():
        raise RuntimeError("Interrupted operation. Run python3 install.py recover first.")
    current = snapshot()
    managed = current["files"].get(APP, "").startswith(MARK)
    saved = {}
    if action in ("install", "rollback") and previous.exists():
        saved = json.loads(previous.read_text())
    if action == "install":
        release = build()
        target = dict(files={name: (release / name).read_text() for name in FILES},
                      enabled=[APP, TIMER], active=[APP, TIMER])
        try:
            run("loginctl", "enable-linger", getpass.getuser())
        except BaseException:
            shutil.rmtree(release)
            raise
    elif not managed:
        raise RuntimeError("No installer-managed PHOSPHOR service found.")
    elif action == "rollback":
        if not rollback_candidate(saved, current):
            raise RuntimeError("No previous published release available. Rollback starts at 1.0.0.")
        target = saved
    else:
        target = dict(files={}, enabled=[], active=[])

    write(recovery, json.dumps(current))
    try:
        apply(target)
        if action == "install":
            verify()
        elif APP in target["active"]:
            verify(TIMER in target["active"])
    except BaseException:
        print("Restoring previous service configuration.", file=sys.stderr)
        apply(current)
        recovery.unlink()
        if action == "install":
            shutil.rmtree(release)
        raise
    # Recovery may restore any working installation. Only keep a published
    # release after success. Reinstalling the same version preserves its fallback.
    if action == "install" and rollback_candidate(current, target):
        recovery.replace(previous)
        prune(target, current)
    elif action == "install" and current["files"] and rollback_candidate(saved, target):
        recovery.unlink()
        prune(target, saved)
    else:
        previous.unlink(missing_ok=True)
        recovery.unlink()
        prune(target)
    if action == "uninstall":
        print("Removed startup units and managed releases. Personal data and lingering are unchanged.")
    else:
        print(f"PHOSPHOR {action} completed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("install", "rollback", "uninstall", "recover"), nargs="?", default="install")
    args = parser.parse_args()
    check_host()
    os.umask(0o077)
    ROOT.mkdir(parents=True, exist_ok=True)
    with (ROOT / "install.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        change(args.action)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(f"Setup failed: {error}")
