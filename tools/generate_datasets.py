#!/usr/bin/env python3
"""
PRISM - dataset generator
=========================
Creates the sample CSV files used by the PRISM project.

The data is SYNTHETIC: it is produced by the formulas below with a fixed
random seed, so the files are identical on every run and no real-world
measurements are claimed. The values are shaped to look realistic and to
contain meaningful correlations for the analysis features to demonstrate.

Usage:   python3 tools/generate_datasets.py
Output:  datasets/*.csv  and  datasets/README.md
"""
import math
import os
import random
from datetime import date, timedelta

SEED = 20261203
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "datasets")


def write_csv(filename, header, rows):
    path = os.path.join(OUT_DIR, filename)
    with open(path, "w", newline="") as f:
        f.write(",".join(header) + "\n")
        for row in rows:
            f.write(",".join(str(v) for v in row) + "\n")
    print("wrote %-24s %4d rows" % (filename, len(rows)))


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def weather_rows(rng, year, city, base_temp, swing, rain_chance, monsoon_boost):
    """One year of daily weather for one city."""
    rows = []
    start = date(year, 1, 1)
    for day in range(365):
        d = start + timedelta(days=day)
        season = math.sin(2 * math.pi * (day - 105) / 365.0)
        temp = base_temp + swing * season + rng.uniform(-1.5, 1.5)
        humidity = 70 - 1.6 * (temp - base_temp) + rng.uniform(-4, 4)
        pressure = 1012 + 4 * math.cos(2 * math.pi * (day - 30) / 365.0) + rng.uniform(-2, 2)
        wind = 14 + 6 * math.sin(2 * math.pi * (day - 200) / 365.0) + rng.uniform(-3, 3)
        rain = 0.0
        chance = rain_chance + (monsoon_boost if 180 <= day <= 270 else 0.0)
        if rng.random() < chance:
            rain = rng.expovariate(1 / 8.0)
        rows.append([
            d.isoformat(),
            "%.1f" % temp,
            "%.0f" % clamp(humidity, 30, 95),
            "%.1f" % pressure,
            "%.1f" % clamp(wind, 2, 60),
            "%.1f" % rain,
            city,
        ])
    return rows


def make_weather_clean(rng):
    header = ["Date", "Temperature_C", "Humidity_Pct", "Pressure_hPa", "Wind_kmh", "Rainfall_mm", "City"]
    rows = weather_rows(rng, 2026, "Karachi", 26.0, 7.0, 0.06, 0.10)
    write_csv("weather_clean.csv", header, rows)
    return header, rows


def make_weather_messy(rng, header, clean_rows):
    """The same data with the problems real files have."""
    rows = [list(r) for r in clean_rows]
    junk = ["N/A", "abc", "twenty", "12..5", "?", "null", "30C"]

    # invalid values
    for _ in range(28):
        r = rng.randrange(len(rows))
        c = rng.randrange(1, 6)
        rows[r][c] = rng.choice(junk)
    # missing values
    for _ in range(45):
        r = rng.randrange(len(rows))
        c = rng.randrange(1, 7)
        rows[r][c] = ""
    # stray spaces
    for _ in range(30):
        r = rng.randrange(len(rows))
        c = rng.randrange(0, 7)
        rows[r][c] = "  " + str(rows[r][c]) + " "
    # duplicate rows
    for _ in range(18):
        r = rng.randrange(len(rows))
        rows.insert(rng.randrange(len(rows)), list(rows[r]))

    messy_header = ["Date", " Temperature_C ", "Humidity_Pct", "Pressure_hPa", "Wind_kmh",
                    "Rainfall_mm", "City"]
    write_csv("weather_messy.csv", messy_header, rows)


def make_weather_lahore(rng):
    header = ["Date", "Temperature_C", "Humidity_Pct", "Pressure_hPa", "Wind_kmh", "Rainfall_mm", "City"]
    rows = weather_rows(rng, 2026, "Lahore", 24.0, 11.0, 0.10, 0.18)
    write_csv("weather_lahore.csv", header, rows)


def make_rainfall(rng):
    header = ["Month", "Karachi_mm", "Lahore_mm", "Islamabad_mm", "Peshawar_mm",
              "Quetta_mm", "Avg_Temp_C"]
    base = {
        "Karachi_mm": 5, "Lahore_mm": 40, "Islamabad_mm": 55,
        "Peshawar_mm": 45, "Quetta_mm": 18,
    }
    monsoon = [0.3, 0.4, 0.7, 1.0, 1.3, 1.8, 3.2, 3.4, 2.2, 0.9, 0.4, 0.3]
    rows = []
    for m in range(12):
        row = [date(2026, m + 1, 1).strftime("%b")]
        for name, b in base.items():
            value = b * monsoon[m] + rng.uniform(-3, 3)
            row.append("%.1f" % max(0.0, value))
        row.append("%.1f" % (24 + 9 * math.sin(2 * math.pi * (m - 3) / 12.0) + rng.uniform(-0.8, 0.8)))
        rows.append(row)
    write_csv("rainfall.csv", header, rows)


def make_population(rng):
    header = ["Year", "City", "Population", "Growth_Pct", "Area_km2", "Density_per_km2",
              "Literacy_Pct"]
    cities = [
        ("Karachi", 16_000_000, 3_530, 2.4, 78),
        ("Lahore", 12_500_000, 1_772, 2.7, 80),
        ("Islamabad", 1_150_000, 906, 3.1, 88),
        ("Peshawar", 2_300_000, 1_257, 2.9, 70),
        ("Quetta", 1_200_000, 2_653, 2.6, 66),
        ("Multan", 1_900_000, 3_721, 2.3, 68),
        ("Faisalabad", 3_500_000, 1_226, 2.2, 72),
        ("Hyderabad", 1_700_000, 993, 2.0, 71),
        ("Rawalpindi", 2_300_000, 259, 2.5, 82),
        ("Sialkot", 1_000_000, 233, 2.4, 76),
    ]
    rows = []
    for name, pop, area, growth, literacy in cities:
        p = float(pop)
        for year in range(2014, 2027):
            g = growth + rng.uniform(-0.4, 0.4)
            rows.append([
                year, name, int(round(p)), "%.2f" % g, area,
                "%.1f" % (p / area), "%.1f" % (literacy + 0.35 * (year - 2014) + rng.uniform(-0.5, 0.5)),
            ])
            p *= 1 + g / 100.0
    write_csv("population.csv", header, rows)


def make_earthquakes(rng):
    header = ["EventID", "Date", "Latitude", "Longitude", "Depth_km", "Magnitude", "Region"]
    regions = [
        ("Hindu Kush", 36.0, 71.0, 15, 60, 190),
        ("Karakoram", 35.5, 76.0, 10, 45, 120),
        ("Sulaiman Range", 30.5, 67.5, 8, 35, 90),
        ("Makran Coast", 25.0, 62.5, 5, 30, 60),
        ("Indus Valley", 28.0, 69.0, 5, 25, 40),
        ("Kirthar Range", 27.0, 66.5, 8, 30, 70),
    ]
    rows = []
    start = date(2020, 1, 1)
    for i in range(300):
        name, lat, lon, dmin, dmax, dmean = rng.choice(regions)
        mag = 3.0 + rng.expovariate(1 / 0.9)
        mag = min(mag, 7.6)
        depth = clamp(dmean + (mag - 4.0) * 12 + rng.uniform(-dmin, dmax), 2, 260)
        d = start + timedelta(days=rng.randrange(0, 2200))
        rows.append([
            "EQ-%04d" % (i + 1), d.isoformat(),
            "%.3f" % (lat + rng.uniform(-1.2, 1.2)),
            "%.3f" % (lon + rng.uniform(-1.2, 1.2)),
            "%.1f" % depth, "%.1f" % mag, name,
        ])
    rows.sort(key=lambda r: r[1])
    write_csv("earthquakes.csv", header, rows)


def make_air_quality(rng):
    header = ["Date", "PM25", "PM10", "NO2", "SO2", "CO_mg", "AQI"]
    rows = []
    start = date(2026, 1, 1)
    for day in range(200):
        d = start + timedelta(days=day)
        pm25 = clamp(55 + 25 * math.sin(2 * math.pi * day / 60.0) + rng.uniform(-10, 10), 8, 200)
        pm10 = clamp(pm25 * 1.7 + rng.uniform(-12, 12), 15, 400)
        no2 = clamp(pm25 * 0.45 + rng.uniform(-6, 6), 4, 120)
        so2 = clamp(12 + 6 * math.sin(2 * math.pi * day / 90.0) + rng.uniform(-3, 3), 2, 60)
        co = clamp(0.8 + pm25 / 120.0 + rng.uniform(-0.2, 0.2), 0.2, 4.0)
        aqi = clamp(pm25 * 1.9 + no2 * 0.5 + rng.uniform(-8, 8), 20, 400)
        rows.append([d.isoformat(), "%.1f" % pm25, "%.1f" % pm10, "%.1f" % no2,
                     "%.1f" % so2, "%.2f" % co, "%.0f" % aqi])
    write_csv("air_quality.csv", header, rows)


def write_readme():
    text = """# PRISM sample datasets

All files are **synthetic** - generated by `tools/generate_datasets.py`
with a fixed random seed so that every run produces the same data. They
are shaped to look realistic and to contain clear correlations, but no
real-world measurements are claimed.

| File | Rows | Columns | Purpose |
|------|------|---------|---------|
| `weather_clean.csv` | 365 | 7 | Daily weather for Karachi - a clean file to start with |
| `weather_messy.csv` | 383 | 7 | The same data with missing values, invalid text, stray spaces and 18 duplicate rows |
| `weather_lahore.csv` | 365 | 7 | Second city - another clean file to try |
| `rainfall.csv` | 12 | 7 | Monthly rainfall of five cities - small file for quick demos |
| `population.csv` | 130 | 7 | Ten cities over thirteen years - grouped text plus numeric columns |
| `earthquakes.csv` | 300 | 7 | Earthquake catalogue - used for Top-K ("10 strongest quakes") |
| `air_quality.csv` | 200 | 7 | Six numeric columns with strong correlations - used for the correlation graph |

## Problems planted in `weather_messy.csv`

* **Missing cells** - empty fields in the numeric columns and the city column.
* **Invalid cells** - text such as `N/A`, `abc`, `twenty`, `12..5`, `?`, `null`, `30C`
  inside numeric columns.
* **Duplicate rows** - 18 rows that repeat an earlier row exactly.
* **Stray spaces** - cells with leading and trailing blanks.
* **Header spaces** - the second column name is written as `" Temperature_C "`.

## Column types

`Date`, `City`, `Month` and `Region` are text columns; every other column is
numeric. PRISM detects the types automatically when the file is imported.
"""
    with open(os.path.join(OUT_DIR, "README.md"), "w") as f:
        f.write(text)
    print("wrote README.md")


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    rng = random.Random(SEED)
    header, rows = make_weather_clean(rng)
    make_weather_messy(rng, header, rows)
    make_weather_lahore(rng)
    make_rainfall(rng)
    make_population(rng)
    make_earthquakes(rng)
    make_air_quality(rng)
    write_readme()


if __name__ == "__main__":
    main()
