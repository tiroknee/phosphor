"""One bounded Open-Meteo update. Run with --location ZIP or --location 'City, State'."""
import argparse
import datetime as dt
import json
import math
import os
from pathlib import Path
import re
import sys
import tempfile
import time
import unicodedata
from urllib.parse import urlencode
from urllib.request import Request, urlopen
from zoneinfo import ZoneInfo


def fetch(endpoint, params):
    url = endpoint + '?' + urlencode(params, safe=',')
    request = Request(url, headers={'User-Agent': 'PHOSPHOR/0.3'})
    with urlopen(request, timeout=8) as response:
        return json.loads(response.read(131072))


def write_atomic(path, text):
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(mode='w', dir=path.parent, delete=False) as f:
        f.write(text)
    try:
        os.replace(f.name, path)
    finally:
        Path(f.name).unlink(missing_ok=True)


def lookup(query):
    name, _, region = query.partition(',')
    name = name.strip()
    postal = bool(re.fullmatch('[0-9]{5}', name))
    params = dict(name=name, count=20, countryCode='US')
    places = fetch('https://geocoding-api.open-meteo.com/v1/search', params).get('results', [])
    matches = [p for p in places if p.get('country_code') == 'US'
               and (name in p.get('postcodes', []) if postal else
                    name.casefold() == p['name'].casefold())
               and (not region or region.strip().casefold() == p.get('admin1','').casefold())]
    if len(matches) != 1:
        raise ValueError('Use a unique US ZIP or city and full state name')
    p = matches[0]
    ZoneInfo(p['timezone'])
    city = unicodedata.normalize('NFKD', p['name']).encode('ascii','ignore').decode()
    city = re.sub('[^A-Z0-9 .-]', '', city.upper()).strip()[:18]
    if not city:
        raise ValueError('No city label')
    return f"{p['latitude']:.2f} {p['longitude']:.2f} {p['timezone']} {city}"


def number(v, low=-120, high=80):
    if type(v) not in (int, float) or not math.isfinite(v) or not low <= v <= high:
        raise ValueError('Invalid weather reading')
    return v


def forecast(place):
    lat, lon, zone, _ = place.split(' ', 3)
    data = fetch('https://api.open-meteo.com/v1/forecast', dict(
        latitude=lat, longitude=lon,
        current='temperature_2m,weather_code,wind_speed_10m,wind_direction_10m',
        daily='weather_code,temperature_2m_max,temperature_2m_min',
        timezone=zone, forecast_days=4))
    current, daily = data['current'], data['daily']
    tz = ZoneInfo(zone)
    stamp = dt.datetime.fromisoformat(current['time']).replace(tzinfo=tz)
    if not -900 <= time.time()-stamp.timestamp() <= 7200:
        raise ValueError('Observation time outside expected range')
    lines = [place, f"{int(stamp.timestamp())} {number(current['temperature_2m'])} "
             f"{number(current['weather_code'],0,99)} {number(current['wind_speed_10m'],0,500)} "
             f"{number(current['wind_direction_10m'],0,360)}"]
    start = dt.date.fromisoformat(daily['time'][0])
    for i in range(4):
        date = start+dt.timedelta(days=i)
        if daily['time'][i] != date.isoformat():
            raise ValueError('Unexpected forecast dates')
        high = number(daily['temperature_2m_max'][i])
        low = number(daily['temperature_2m_min'][i])
        code = number(daily['weather_code'][i],0,99)
        if low > high or type(code) is not int:
            raise ValueError('Invalid forecast')
        lines.append(f"{date:%Y%m%d} {code} {high} {low}")
    return '\n'.join(lines)+'\n'


def update(folder, query):
    location = folder/'location'
    if query:
        place = lookup(query)
        write_atomic(location, place+'\n')
    else:
        place = location.read_text().strip()
    write_atomic(folder/'forecast', forecast(place))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--location')
    args = parser.parse_args()
    config = Path(os.environ.get('XDG_CONFIG_HOME') or Path.home()/'.config')
    try:
        update(config/'phosphor', args.location)
    except (OSError, ValueError, KeyError, TypeError, IndexError, OverflowError):
        print('Weather update unavailable. Check location and connectivity.', file=sys.stderr)
        sys.exit(1)
