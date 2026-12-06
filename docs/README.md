# docs/ — evidence

## pipeline.png

The steps of the batch pipeline and the data structure behind each step. It is drawn
by `tools/make_diagram.py` and used in the report.

## logs/

All files are produced by `tools/verify.sh`, except the two benchmark files.

| File | Produced by | Content |
|---|---|---|
| `unit_tests.log` | `tools/verify.sh` | The 29 unit tests in a normal build |
| `asan_unit_tests.log` | `tools/verify.sh` | The unit tests under AddressSanitizer + UBSan |
| `asan_console_pipeline.log` | `tools/verify.sh` | The full pipeline under AddressSanitizer + UBSan |
| `valgrind_unit_tests.log` | `tools/verify.sh` | The unit tests under Valgrind (leak check) |
| `valgrind_console_pipeline.log` | `tools/verify.sh` | The full pipeline under Valgrind |
| `console_pipeline.log` | `tools/verify.sh` | The pipeline on `datasets/weather_messy.csv` |
| `benchmark_large.log` | `tools/generate_large.py` + console program | The pipeline on 20,000 rows (timings) |
| `benchmark_large_report.txt` | the same run | The full text report with the benchmarks on 20,000 values |

The benchmark run is:

```
python3 tools/generate_large.py 20000 build/weather_large.csv
./build/prism_console --load build/weather_large.csv --pipeline \
    --report docs/logs/benchmark_large_report.txt --topk 5 --bench 20000
```

This edition has no screenshots: it has no graphical interface.
