import datetime as dt
import os
import time
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import agenda


def calendar(*events):
    body = "BEGIN:VCALENDAR\nVERSION:2.0\n"
    for i, event in enumerate(events):
        body += f"BEGIN:VEVENT\nUID:{i}\nDTSTAMP:20260301T010000Z\n{event}\nEND:VEVENT\n"
    return (body+"END:VCALENDAR\n").encode()


class AgendaTest(unittest.TestCase):
    def test_local_days(self):
        raw = calendar(
            "DTSTART;VALUE=DATE:20260307\nDTEND;VALUE=DATE:20260309\nSUMMARY:Holiday",
            "DTSTART:20260308T073000Z\nDTEND:20260308T080000Z\nSUMMARY:Late",
            "DTSTART:20260308T070000Z\nDTEND:20260308T110000Z\nSUMMARY:Overnight",
            "DTSTART;TZID=America/New_York:20260307T120000\nDURATION:PT1H\nRRULE:FREQ=DAILY;COUNT=3\nEXDATE;TZID=America/New_York:20260309T120000\nSUMMARY:Café",
            "DTSTART:20260308T120000Z\nSTATUS:CANCELLED\nSUMMARY:Skip")
        now = dt.datetime(2026,3,8,12,tzinfo=dt.timezone.utc).timestamp()
        rows = [line.split(" ", 4) for line in agenda.agenda(raw, "America/Los_Angeles", now).splitlines()[1:]]
        self.assertEqual(int(rows[2][3])-int(rows[2][2]), 4*3600)
        self.assertEqual(rows[2][2:4], rows[4][2:4])
        self.assertEqual([f"{date} {minute} {label}" for date, minute, _, _, label in rows], [
            "20260307 -1 HOLIDAY", "20260307 540 CAFE","20260307 1380 OVERNIGHT",
            "20260307 1410 LATE","20260308 -2 OVERNIGHT","20260308 -1 HOLIDAY",
            "20260308 540 CAFE"])
        self.assertEqual(agenda.title("x"*50), "X"*25+"...")
        self.assertEqual(agenda.title(""), "BUSY")

    def test_floating_time_uses_display_zone(self):
        raw = calendar("DTSTART:20260308T120000\nDTEND:20260308T130000\nSUMMARY:Lunch")
        now = dt.datetime(2026, 3, 8, 12, tzinfo=dt.timezone.utc)
        try:
            with patch.dict(os.environ, TZ="UTC"):
                time.tzset()
                result = agenda.agenda(raw, "America/Los_Angeles", now.timestamp())
        finally:
            time.tzset()
        row = result.splitlines()[1].split()
        self.assertEqual(row[:2], ["20260308", "720"])
        self.assertEqual(int(row[2]), int(now.replace(hour=19).timestamp()))
        self.assertEqual(int(row[3]), int(now.replace(hour=20).timestamp()))

    @patch("agenda.build_opener")
    def test_switch_failure_cannot_mix_feeds(self, opener):
        with TemporaryDirectory() as tmp:
            folder = Path(tmp)
            source, cache = folder/"google.ical", folder/"agenda"
            old = "https://calendar.google.com/calendar/ical/test/private-old/basic.ics"
            new = old.replace("private-old", "private-new")
            source.write_text(old)
            cache.write_text("old cache")
            response = opener.return_value.open.return_value.__enter__.return_value
            response.read.return_value = calendar()
            with patch("agenda.write_atomic", side_effect=[None, OSError()]):
                with self.assertRaises(OSError):
                    agenda.update(folder, new)
            self.assertEqual(source.read_text(), old)
            self.assertEqual(cache.read_text(), "old cache")
            replace = os.replace

            def interrupt(src, dst):
                if dst == cache:
                    raise OSError("interrupted publication")
                replace(src, dst)

            with patch("agenda.os.replace", side_effect=interrupt):
                with self.assertRaises(OSError):
                    agenda.update(folder, new)
            self.assertEqual(source.read_text().strip(), new)
            self.assertFalse(cache.exists())
            agenda.update(folder)
            self.assertTrue(cache.exists())
            response.read.side_effect = lambda _: (agenda.disconnect(folder), calendar())[1]
            agenda.update(folder)
            self.assertFalse(source.exists() or cache.exists())

    @patch("agenda.build_opener")
    def test_cache(self, opener):
        with TemporaryDirectory() as tmp:
            folder = Path(tmp)
            response = opener.return_value.open.return_value.__enter__.return_value
            response.read.return_value = calendar()
            url = "https://calendar.google.com/calendar/ical/test/private-example/basic.ics"
            with self.assertRaises(ValueError):
                agenda.update(folder, "https://example.com")
            opener.assert_not_called()
            agenda.update(folder, url)
            cached = (folder/"agenda").read_text()
            self.assertNotIn(url, cached)
            for name in ("agenda", "google.ical"):
                self.assertEqual((folder/name).stat().st_mode & 0o077, 0)
            opener.return_value.open.side_effect = OSError()
            with self.assertRaises(OSError):
                agenda.update(folder)
            self.assertEqual((folder/"agenda").read_text(), cached)


if __name__ == "__main__":
    unittest.main()
