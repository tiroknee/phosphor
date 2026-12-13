"""Read one private Google Calendar feed and publish a minimal offline agenda."""
import argparse
import datetime as dt
import getpass
import os
from pathlib import Path
import re
import sys
import time
import unicodedata
from urllib.request import build_opener, HTTPRedirectHandler
from zoneinfo import ZoneInfo

from icalendar import Calendar
import recurring_ical_events
from weather import write_atomic


def title(value):
    plain = unicodedata.normalize("NFKD", str(value)).encode("ascii", "ignore").decode()
    label = " ".join(re.sub(r"[^A-Z0-9:. /%()-]", " ", plain.upper()).split())
    return (label[:25]+"..." if len(label) > 28 else label) or "BUSY"


def agenda(raw, zone, now):
    tz = ZoneInfo(zone) if zone != "SYSTEM" else None
    today = dt.datetime.fromtimestamp(now, tz).date()
    first, limit = today-dt.timedelta(days=7), today+dt.timedelta(days=32)
    cal = Calendar.from_ical(raw)
    if cal.name != "VCALENDAR" or any(e.errors for e in cal.walk("VEVENT")):
        raise ValueError("Invalid calendar")
    rows = []
    # Include a margin for events whose source zone differs from the display.
    events = recurring_ical_events.of(cal).between(first-dt.timedelta(days=2),
                                                   limit+dt.timedelta(days=2))
    for event in events:
        if event.get("STATUS") == "CANCELLED":
            continue
        start, end = event.start, event.end
        timed = isinstance(start, dt.datetime)
        if timed:
            if start.tzinfo is not None:
                start, end = start.astimezone(tz), end.astimezone(tz)
            day = start.date()
            last = max(day, (end-dt.timedelta(microseconds=1)).date())
        else:
            day, last = start, end-dt.timedelta(days=1)
        current = max(first, day)
        while current <= last and current < limit:
            minute = -1 if not timed else -2 if current != day else start.hour*60+start.minute
            rows.append((current, minute, int(start.timestamp()) if timed else 0,
                         int(end.timestamp()) if timed else 0, title(event.get("SUMMARY", ""))))
            current += dt.timedelta(days=1)
    header = f"AGENDA2 {int(now)} {zone} {first:%Y%m%d} {limit:%Y%m%d}\n"
    return header+"".join(f"{date:%Y%m%d} {minute} {begin} {finish} {label}\n"
                          for date, minute, begin, finish, label in sorted(rows))


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def update(folder, address=None):
    source = folder/"google.ical"
    url = address if address is not None else source.read_text().strip()
    if not re.fullmatch(r"https://calendar\.google\.com/calendar/ical/[^/?#\s]+/private-[a-zA-Z0-9_-]+/basic\.ics", url):
        raise ValueError("Expected a Google secret iCal address")
    loc = folder/"location"
    zone = loc.read_text().split()[2] if loc.exists() else "SYSTEM"
    with build_opener(NoRedirect()).open(url, timeout=12) as response:
        data = response.read(8*1024*1024+1)
    if len(data) > 8*1024*1024:
        raise ValueError("Calendar too large")
    result = agenda(data, zone, time.time())
    if address is not None:
        write_atomic(source, url+"\n")
    elif not source.exists() or source.read_text().strip() != url:
        return
    write_atomic(folder/"agenda", result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--connect", action="store_true")
    mode.add_argument("--disconnect", action="store_true")
    args = parser.parse_args()
    folder = Path(os.getenv("XDG_CONFIG_HOME") or Path.home()/".config")/"phosphor"
    try:
        if args.disconnect:
            (folder/"google.ical").unlink(missing_ok=True)
            (folder/"agenda").unlink(missing_ok=True)
        elif args.connect:
            if not sys.stdin.isatty():
                sys.exit("Use an interactive terminal.")
            update(folder, getpass.getpass("Google secret iCal address (hidden): ").strip())
            print("Calendar connected.")
        else:
            update(folder)
    except Exception:
        # Network and parsing errors may include the feed URL or event text.
        sys.exit("Calendar unavailable. Check the secret iCal address and connection.")
