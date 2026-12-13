import datetime as dt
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
