"""Exercise real unit files and release storage with a simulated Pi user manager."""
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import install as setup


class InstallerTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.home = Path(tmp.name)
        self.enabled = set()
        self.active = set()
        self.version = "1.0.0"
        self.beats = 0
        self.frozen = False
        self.bad_build = False
        for obj, name, value in (
            (setup, "HOME", self.home),
            (setup, "ROOT", self.home / ".local/share/phosphor"),
            (setup, "UNITS", self.home / ".config/systemd/user"),
            (setup, "query", self.query), (setup, "run", self.run_command),
            (setup.time, "sleep", lambda _: None),
            (setup.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, "install ok installed")),
        ):
            mock = patch.object(obj, name, value)
            mock.start()
            self.addCleanup(mock.stop)
        setup.ROOT.mkdir(parents=True)
        setup.UNITS.mkdir(parents=True)

    def query(self, verb, name, flag, key, value):
        if key == "MainPID":
            return "123"
        if key == "WatchdogTimestampMonotonic":
            self.beats += int(not self.frozen)
            return str(self.beats)
        if key == "FragmentPath":
            path = setup.UNITS / name
            return str(path) if path.exists() else ""
        if key == "UnitFileState":
            return "enabled" if name in self.enabled else "disabled"
        if key == "ActiveState":
            return "active" if name in self.active else "inactive"
        self.fail(key)

    def run_command(self, cmd, *args, **kwargs):
        if cmd == "make":
            if self.bad_build:
                raise RuntimeError("build failure")
            release = kwargs["cwd"]
            self.assertTrue((release / "src/native/health.hpp").exists())
            self.assertTrue((release / "src/core/rescue.hpp").exists())
            self.assertTrue((release / "src/core/rescue_coast.hpp").exists())
            self.assertTrue((release / "src/core/controller.hpp").is_file())
            self.assertTrue((release / "src/native/main.cpp").is_file())
            self.assertFalse((release / "tests").exists())
            self.assertEqual((release / "VERSION").read_text(), (setup.SOURCE / "VERSION").read_text())
            (release / "VERSION").write_text(self.version)
            (release / "build").mkdir()
            (release / "build/phosphor").touch()
        elif cmd == "systemctl":
            verb, name = args[1], args[-1]
            if verb == "is-active":
                self.assertIn(name, self.active)
            elif verb in ("start", "enable"):
                self.assertTrue((setup.UNITS / name).is_file())
                if name != setup.SAMPLER:
                    (self.active if verb == "start" else self.enabled).add(name)
            elif verb in ("stop", "disable"):
                (self.active if verb == "stop" else self.enabled).discard(name)
            else:
                self.assertEqual(verb, "daemon-reload")
        else:
            self.assertIn(cmd, ("loginctl", "pkg-config", "systemd-analyze"))

    def test_fresh_upgrade_rollback_uninstall(self):
        private = {}
        for name in (".config/phosphor/settings", ".config/phosphor/google.ical",
                     ".config/phosphor/agenda", ".config/phosphor/location",
                     ".config/phosphor/forecast", "Pictures/PHOSPHOR/photo.jpg"):
            path = self.home / name
            path.parent.mkdir(parents=True, exist_ok=True)
            private[path] = b"sample data"
            path.write_bytes(private[path])
        untouched = setup.ROOT / "release-unrelated"
        untouched.mkdir()
        setup.change("install")
        first = setup.snapshot()
        self.assertEqual(self.enabled, {setup.APP, setup.TIMER})
        self.assertEqual(self.active, self.enabled)
        self.assertIn("%h/.local/share/phosphor/release-", first["files"][setup.APP])
        with self.assertRaisesRegex(RuntimeError, "No previous"):
            setup.change("rollback")
        self.version = "1.1.0"
        setup.change("install")
        self.assertNotEqual(first, setup.snapshot())
        setup.change("install")  # Reinstalling 1.1 must preserve 1.0.
        setup.change("rollback")
        self.assertEqual(first, setup.snapshot())
        setup.change("uninstall")
        self.assertEqual(list(setup.ROOT.glob("release-*")), [untouched])
        self.assertFalse(self.enabled or self.active or setup.snapshot()["files"])
        self.assertEqual(private, {p: p.read_bytes() for p in private})

    def test_legacy(self):
        for version in ("0.6", "0.9"):
            with self.subTest(version=version):
                for name in setup.FILES:
                    text = (setup.SOURCE / name).read_text()
                    if version == "0.6":
                        if name != setup.APP:
                            continue
                        text = "\n".join(line for line in text.split("\n") if not line.startswith(
                            ("StateDirectory", "Watchdog", "Environment=PHOSPHOR", "ExecStopPost")))
                    (setup.UNITS / name).write_text(text)
                self.enabled.add(setup.APP)
                self.active.add(setup.APP)
                old = setup.snapshot()
                self.frozen = True
                with self.assertRaisesRegex(RuntimeError, "heartbeat"):
                    setup.change("install")
                self.assertEqual(old, setup.snapshot())
                self.frozen = False
                setup.change("install")
                self.assertFalse((setup.ROOT / "previous.json").exists())
                upgraded = setup.snapshot()
                # Even a snapshot saved by the old installer must be refused.
                (setup.ROOT / "previous.json").write_text(json.dumps(old))
                with self.assertRaisesRegex(RuntimeError, "published"):
                    setup.change("rollback")
                self.assertEqual(upgraded, setup.snapshot())
                setup.change("uninstall")

    def test_reject_unpublished_builds(self):
        for version in ("0.9.0", "1.0.0-dev", "1.1.0-rc1", "unknown", None):
            with self.subTest(version=version):
                self.version = version or "1.0.0"
                setup.change("install")
                if version is None:
                    setup.release_folder(setup.snapshot()["files"][setup.APP]).joinpath("VERSION").unlink()
                self.version = "1.1.0"
                setup.change("install")
                self.assertFalse((setup.ROOT / "previous.json").exists())
                with self.assertRaisesRegex(RuntimeError, "published"):
                    setup.change("rollback")
                setup.change("uninstall")

    def test_only_last_published_release_survives(self):
        for version in ("1.0.0", "1.1.0", "1.2.0-dev", "1.2.0"):
            self.version = version
            setup.change("install")
        self.assertEqual(len(list(setup.ROOT.glob("release-*"))), 2)
        setup.change("rollback")
        self.assertEqual(setup.published_version(setup.snapshot()), (1, 1, 0))
        with self.assertRaisesRegex(RuntimeError, "published"):
            setup.change("rollback")

    def test_single_heartbeat_and_restart_are_rejected(self):
        for restart in (False, True):
            def field(verb, name, flag, key, value):
                if key == "MainPID":
                    return "456" if restart and self.beats >= 3 else "123"
                self.beats += 1
                return str(self.beats if restart else min(1, self.beats-1))

            self.beats = 0
            with patch.object(setup, "query", field), patch.object(setup, "ctl"):
                with self.assertRaisesRegex(RuntimeError, "heartbeat"):
                    setup.verify()

    def test_failure_restores_running_release(self):
        setup.change("install")
        before = setup.snapshot()
        self.bad_build = True
        with self.assertRaisesRegex(RuntimeError, "build failure"):
            setup.change("install")
        self.assertEqual(before, setup.snapshot())
        self.bad_build = False
        self.frozen = True
        with self.assertRaisesRegex(RuntimeError, "heartbeat"):
            setup.change("install")
        self.assertEqual(before, setup.snapshot())
        self.assertEqual(len(list(setup.ROOT.glob("release-*"))), 1)

    def test_interrupted_upgrade(self):
        setup.change("install")
        before = setup.snapshot()
        (setup.ROOT / "recovery.json").write_text(json.dumps(before))
        (setup.UNITS / setup.TIMER).unlink()
        with self.assertRaisesRegex(RuntimeError, "Interrupted"):
            setup.change("install")
        setup.change("recover")
        self.assertEqual(before, setup.snapshot())

    def test_modified_managed_unit(self):
        setup.change("install")
        unit = setup.UNITS / setup.TIMER
        unit.write_text(unit.read_text() + "# custom\n")
        with self.assertRaisesRegex(RuntimeError, "modified unit"):
            setup.change("uninstall")
        self.assertIn(setup.APP, self.active)

    def test_custom_unit(self):
        unit = setup.UNITS / setup.APP
        unit.write_text("custom")
        with self.assertRaisesRegex(RuntimeError, "modified unit"):
            setup.change("install")
        self.assertEqual(unit.read_text(), "custom")


if __name__ == "__main__":
    unittest.main()
