"""Local PHOSPHOR service history. Times and file boundaries use UTC."""
import argparse
from collections import Counter
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(os.environ.get("STATE_DIRECTORY", Path.home() / ".local/state/phosphor-health"))
DAY = 86400


def stamp(t):
    return datetime.fromtimestamp(t, timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def append(path, row):
    with path.open("a") as stream:
        print(row, file=stream)


def read_lines(path):
    return path.read_text().splitlines() if path.exists() else []


def read_number(path, scale=1):
    try:
        return round(float(Path(path).read_text().split()[0]) / scale, 2)
    except (OSError, ValueError, IndexError):
        return None


def snapshot(now):
    keys = "ActiveState,MainPID,NRestarts,CPUUsageNSec,InvocationID"
    output = subprocess.check_output(
        ["systemctl", "--user", "show", "phosphor.service", "-p", keys], text=True, timeout=10)
    service = dict(line.split("=", 1) for line in output.splitlines())
    pid = int(service["MainPID"])
    rss = None
    if pid:
        try:
            pages = int(Path(f"/proc/{pid}/statm").read_text().split()[1])
            rss = round(pages * os.sysconf("SC_PAGE_SIZE") / 1048576, 2)
        except (OSError, IndexError, ValueError):
            pass  # The process can exit between systemctl and /proc.
    cpu = service.get("CPUUsageNSec", "")
    return dict(time=now, state=service["ActiveState"], pid=pid, rss_mb=rss,
                restarts=int(service["NRestarts"]), invocation=service.get("InvocationID"),
                cpu_ns=int(cpu) if cpu.isdecimal() else None,
                uptime=read_number("/proc/uptime"),
                temp_c=read_number("/sys/class/thermal/thermal_zone0/temp", 1000))


def cpu_percent(previous, current):
    if not previous or not current["invocation"] or previous["invocation"] != current["invocation"]:
        return None
    if any(r[k] is None for r in (previous, current) for k in ("uptime", "cpu_ns")):
        return None
    elapsed = current["uptime"] - previous["uptime"]
    used = current["cpu_ns"] - previous["cpu_ns"]
    if elapsed > 0 and used >= 0:
        return round(used / (elapsed * 1e7), 2)


def rows(day):
    for line in read_lines(ROOT / f"samples-{day}.jsonl"):
        try:
            yield json.loads(line)
        except json.JSONDecodeError:
            continue  # Interrupted SD card write.


def summary(start, end):
    counts = Counter()
    samples = []
    for day in range(start // DAY, end // DAY + 1):
        samples.extend(r for r in rows(day) if start <= r["time"] <= end)
        for line in read_lines(ROOT / f"events-{day}.log"):
            parts = line.split()
            if len(parts) >= 2 and parts[0].isdigit() and start <= int(parts[0]) <= end:
                counts[parts[1]] += 1
    samples.sort(key=lambda r: r["time"])
    times = [start] + [s["time"] for s in samples] + [end]
    lines = [f"{stamp(start)} through {stamp(end)}",
             f"Samples {len(samples)}, non-active {sum(s['state'] != 'active' for s in samples)}, "
             f"longest gap {max(b-a for a,b in zip(times,times[1:]))}s"]
    if samples:
        lines.append(f"Latest state {samples[-1]['state']}, systemd restart counter {samples[-1]['restarts']}")
    for field, label in (("rss_mb", "RSS MiB"), ("cpu_pct", "CPU %"), ("temp_c", "Temperature C")):
        values = [s[field] for s in samples if s[field] is not None]
        if values:
            lines.append(f"{label} first {values[0]}, latest {values[-1]}, peak {max(values)}")
    lines.append("Events " + ", ".join(f"{k}={v}" for k,v in sorted(counts.items())))
    return "\n".join(lines)


def maintain(now):
    today = now // DAY
    for path in ROOT.iterdir():
        for prefix, suffix in (("samples-", ".jsonl"), ("events-", ".log"), ("daily-", ".txt")):
            if path.name.startswith(prefix) and path.name.endswith(suffix):
                n = path.name[len(prefix):-len(suffix)]
                if n.isdecimal() and int(n) < today - 13:
                    path.unlink(missing_ok=True)
    # A report written before midnight covers only part of that day.
    # Finalize it on the next sample, even after a multi-day outage.
    for day in range(today-13, today+1):
        report = ROOT / f"daily-{day}.txt"
        if day != today:
            sources = [ROOT / f"samples-{day}.jsonl", ROOT / f"events-{day}.log"]
            modified = max((p.stat().st_mtime_ns for p in sources if p.exists()), default=0)
            if not modified:
                continue
            if (report.exists() and report.stat().st_mtime_ns >= modified
                    and report.read_text().startswith(f"{stamp(day*DAY)} through {stamp((day+1)*DAY-1)}\n")):
                continue
        tmp = report.with_suffix(".tmp")
        tmp.write_text(summary(day*DAY, min(now, (day+1)*DAY-1)) + "\n")
        tmp.replace(report)


def sample(now):
    row = snapshot(now)
    day = now // DAY
    prior = list(rows(day)) or list(rows(day-1))
    row["cpu_pct"] = cpu_percent(prior[-1] if prior else None, row)
    append(ROOT / f"samples-{day}.jsonl", json.dumps(row))
    maintain(now)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["sample", "stop", "report", "events"])
    parser.add_argument("--hours", type=int, default=24, choices=range(1, 337), metavar="1-336")
    parser.add_argument("--since", type=int, help="start at this Unix timestamp")
    args = parser.parse_args()
    os.umask(0o077)
    ROOT.mkdir(mode=0o700, parents=True, exist_ok=True)
    now = int(time.time())
    start = args.since if args.since is not None else now - args.hours * 3600
    if not now - 14*DAY <= start <= now:
        parser.error("start must be within the last 14 days")
    if args.action == "stop":
        result = os.environ.get("SERVICE_RESULT", "unknown")
        code = os.environ.get("EXIT_CODE", "unknown")
        status = os.environ.get("EXIT_STATUS", "unknown")
        append(ROOT / f"events-{now//DAY}.log", f"{now} stop_{result} {code} {status}")
    elif args.action == "sample":
        sample(now)
    elif args.action == "report":
        print(summary(start, now))
    else:
        for day in range(start//DAY, now//DAY+1):
            for line in read_lines(ROOT / f"events-{day}.log"):
                ts, _, detail = line.partition(" ")
                if ts.isdigit() and start <= int(ts) <= now:
                    print(stamp(int(ts)), detail)


if __name__ == "__main__":
    main()
