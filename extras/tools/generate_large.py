#!/usr/bin/env python3
"""
PRISM - large dataset generator (performance testing)
=====================================================
Creates one big synthetic weather CSV file. It is used to measure how the
sorting, searching and indexing algorithms behave on a larger input than the
small sample datasets.

The data is SYNTHETIC and deterministic (fixed random seed).

Usage:   python3 tools/generate_large.py [rows] [output file]
Example: python3 tools/generate_large.py 20000 build/weather_large.csv
Default: 20000 rows, written to build/weather_large.csv
"""
import math
import os
import random
import sys
from datetime import date, timedelta

SEED = 20261203
HEADER = ["Date", "Temperature_C", "Humidity_Pct", "Pressure_hPa",
          "Wind_kmh", "Rainfall_mm", "City"]
CITIES = ["Karachi", "Lahore", "Islamabad", "Peshawar", "Quetta"]


def main():
    rows = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        "build", "weather_large.csv")

    rng = random.Random(SEED)
    start = date(2000, 1, 1)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "w", newline="") as f:
        f.write(",".join(HEADER) + "\n")
        for i in range(rows):
            day = i % 365
            d = start + timedelta(days=i)
            season = math.sin(2 * math.pi * (day - 105) / 365.0)
            temp = 24 + 8 * season + rng.uniform(-2.5, 2.5)
            humidity = max(30, min(95, 70 - 1.6 * (temp - 24) + rng.uniform(-5, 5)))
            pressure = 1012 + 4 * math.cos(2 * math.pi * (day - 30) / 365.0) + rng.uniform(-2, 2)
            wind = max(2, min(60, 14 + 6 * math.sin(2 * math.pi * (day - 200) / 365.0)
                              + rng.uniform(-3, 3)))
            rain = rng.expovariate(1 / 8.0) if rng.random() < 0.18 else 0.0
            f.write("%s,%.1f,%.0f,%.1f,%.1f,%.1f,%s\n" % (
                d.isoformat(), temp, humidity, pressure, wind, rain,
                CITIES[i % len(CITIES)]))
    print("wrote %s (%d rows)" % (out, rows))


if __name__ == "__main__":
    main()
