import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import health as h


class HealthTests(unittest.TestCase):
    def test_interval_cpu(self):
        a = dict(invocation="a", cpu_ns=0, uptime=100)
        b = dict(invocation="a", cpu_ns=30_000_000_000, uptime=400)
        self.assertEqual(h.cpu_percent(a, b), 10)
        self.assertIsNone(h.cpu_percent(a, dict(b, invocation="b")))
        self.assertIsNone(h.cpu_percent(a, a))
        self.assertIsNone(h.cpu_percent(a, dict(b, cpu_ns=None)))

    def test_finalize_partial_day_after_outage(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(h, "ROOT", Path(tmp)):
            now = 20*h.DAY
            with patch.object(h, "snapshot", return_value=dict(time=now, state="active",
                    invocation="", rss_mb=80, temp_c=50, restarts=0)):
                h.sample(now)
            report = h.ROOT / "daily-20.txt"
            self.assertIn("longest gap 0s", report.read_text())
            h.maintain(now+2*h.DAY)
            self.assertIn("longest gap 86399s", report.read_text())
            self.assertIn("23:59:59Z", report.read_text())

    def test_rollover(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(h, "ROOT", Path(tmp)):
            h.append(h.ROOT/"events-6.log", "old")
            h.append(h.ROOT/"events-7.log", "keep")
            h.append(h.ROOT/"events-19.log", f"{20*h.DAY-5} stop_watchdog killed KILL")
            h.append(h.ROOT/"samples-19.jsonl", '{"time":')
            h.append(h.ROOT/"notes.txt", "keep")
            now = 20*h.DAY+1
            with patch.object(h, "snapshot", return_value=dict(time=now, state="inactive",
                    invocation="", rss_mb=None, temp_c=50, restarts=1)):
                h.sample(now)
            self.assertFalse((h.ROOT/"events-6.log").exists())
            self.assertTrue((h.ROOT/"events-7.log").exists())
            self.assertTrue((h.ROOT/"notes.txt").exists())
            self.assertIn("stop_watchdog=1", (h.ROOT/"daily-19.txt").read_text())
            self.assertIn("non-active 1", h.summary(now-300, now))
            self.assertNotIn("stop_watchdog", h.summary(now-1, now))


if __name__ == "__main__":
    unittest.main()
