import datetime as dt
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import weather


class WeatherTest(unittest.TestCase):
    def setUp(self):
        today = dt.datetime.now(dt.timezone.utc).replace(tzinfo=None)
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.place = dict(latitude=40.7128, longitude=-74.006, timezone="UTC",
                          country_code="US", name="Example", admin1="Test", postcodes=["00001"])
        self.data = dict(current=dict(time=today.isoformat(), temperature_2m=6.2,
                                     weather_code=3, wind_speed_10m=11, wind_direction_10m=100),
                         daily=dict(time=[(today.date()+dt.timedelta(days=i)).isoformat() for i in range(4)],
                                    temperature_2m_min=[-1]*4, temperature_2m_max=[9]*4,
                                    weather_code=[61]*4))

    def test_lookup_and_cache(self):
        with patch.object(weather, 'fetch', side_effect=[{'results':[self.place]}, self.data]):
            weather.update(self.folder, '00001')
        location = (self.folder/'location').read_text()
        self.assertEqual(location, '40.71 -74.01 UTC EXAMPLE\n')
        cache = (self.folder/'forecast').read_text()
        self.assertTrue(cache.startswith(location))
        self.assertEqual(len(cache.splitlines()),6)
        with patch.object(weather, 'fetch', side_effect=TimeoutError):
            with self.assertRaises(TimeoutError):
                weather.update(self.folder, None)
        self.data['daily']['temperature_2m_max'][2] = None
        with patch.object(weather, 'fetch', return_value=self.data):
            with self.assertRaises(ValueError):
                weather.update(self.folder, None)
        self.assertEqual(cache,(self.folder/'forecast').read_text())

    def test_ambiguous_location(self):
        with patch.object(weather,'fetch',return_value={'results':[self.place,self.place]}):
            with self.assertRaises(ValueError):
                weather.update(self.folder, 'Example')
        self.assertFalse((self.folder/'location').exists())


if __name__=='__main__':
    unittest.main()
