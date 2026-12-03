# FK1_Telemetry — SD log to CSV

Turns a Testing_FK1 SD log (`*.bin`, log format v3) into **one CSV per record
type**, ready for Excel, Python or the AMS Telemetry Studio. Adapted from
AMS_GitHub `tools/AMS_Telemetry` (AMS_Parser), which only decodes GPS: this one
decodes every record the FK1 firmware writes, including the CAN frames of the
Sevcon and the IVT-S.

No dependencies beyond Python 3.10+. pytest only for the tests.

## Use

```bash
cd tools/FK1_Telemetry
python3 main.py -i /path/to/20260101_100000.bin            # CSVs in /path/to/20260101_100000/
python3 main.py -i /path/to/20260101_100000.bin -o out/    # or in out/
```

The summary shows the firmware version, the duration, the records per source,
whether records were **lost on the board** (gaps in `seq`) and the CSV files.
A file recorded with `FEATURE_SIM_DATA_ENABLE 1` prints a big
**SIMULATED DATA** warning (flag in the file header).

Recordings of this project go in `Testing_FK1/logs/` (git-ignored):
`python3 main.py -i ../../logs/20260101_100004.bin`.

## Charts in the browser (AMS Telemetry Studio)

Every run also writes `studio/` with the 3 companion CSVs of AMS Telemetry
Studio (`AMS_GitHub/tools/AMS_Telemetry`), so its web viewer shows FK1 data:

```bash
cd ~/workdir/AMS_GitHub/tools/AMS_Telemetry
python3 run.py                     # then open http://localhost:8000
```

Drop the **.bin and the 3 files of `studio/` together** (select all 4).
**Not the .bin alone:** the Studio takes only the GPS from a .bin and fills
battery / inverter / ADC with its bundled Motorland sample CSVs.

| Studio file | From | Notes |
|---|---|---|
| `adc_sensors.csv` | `adc.csv` | 12 V, MCU °C; suspension 0 (not fitted) |
| `bms_battery.csv` | `bms.csv` + `inverter.csv` | pack V, Sevcon battery current (+ = discharge), cell min / max, hottest NTC; SOC 0 (not measured) |
| `inverter_can.csv` | `inverter.csv`, 50 Hz | rpm, motor °C, heatsink °C (shown as "inverter"), actual torque |

Cells, NTCs one by one, Id / Iq, currents RMS and the IVT-S are not in the
Studio: use the CSVs above.

## CSV files

Every row starts with `seq` (firmware record counter), `timestamp_ms` (board
tick, ms since boot) and `time_s` (seconds since the first record of the file).
A cell is empty when the firmware sent "no data" (open NTC, sensor not fitted).

| File | Record | Rate (default) | Columns |
|---|---|---|---|
| `file_header.csv` | 0x01 | 1 per file | format, firmware version, `debug_build`, `sim_data` |
| `gps.csv` | 0x30 | every RMC (10 Hz) | UTC, fix, latitude, longitude, km/h, course |
| `adc.csv` | 0x20 | 4 Hz | 12 V battery, VDDA, MCU temperature (+ AMS fields not fitted on FK1) |
| `bms.csv` | 0x40 | 10 Hz (4 Hz in files before 2026-11-28) | pack V, cell min / max / delta / ids, 28 cells (V), 5 NTCs (°C) |
| `can_raw.csv` | 0x10 | every frame | ID, DLC, bytes (hex) |
| `inverter.csv` | 0x10, Sevcon 0x181–0x481 | 200 rows/s | rpm, torque, currents, voltages, motor °C, throttle %, heatsink °C (TPDO4 byte 6, int8, 7-byte frame like the real Gen4; older SIM files with an 8-byte TPDO4 decode bytes 6–7 as int16 1/16 °C, and files before 2026-11-28 have the vehicle speed there) |
| `ivt.csv` | 0x10, IVT-S 0x521/0x525/0x527 | ~61 rows/s | pack current (A), shunt °C, charge (As / Ah), lost frames, error bits |
| `logger_stats.csv` | 0xF0 | after each SD sync | dropped records, worst write / sync ms |

`inverter.csv` and `ivt.csv` hold the **accumulated state after each frame**,
like the firmware: a TPDO4 row still shows the rpm of the last TPDO2. Column
`tpdo` / `result` says which frame produced the row. IVT-S current sign: as
the sensor sends it (the simulation uses negative = discharging).

Records the FK1 firmware does not write today (suspension 0x21, GPS status
0x31, BMS status 0x41, pump 0x50, health 0xF1) are decoded too if they appear.

## Keeping it in step with the firmware

`src/FK1_Parser/log_format.py` mirrors `Core/Inc/Algorithms/AMS_log_format.h`.
`tests/test_log_format.py` reads that header and the BMS config from this repo
and fails if a size, a source ID or a constant no longer matches: change the
firmware and this decoder together.

```bash
python3 -m pytest -q      # from tools/FK1_Telemetry
```

## Files

```text
main.py                     CLI wrapper (python3 main.py -i FILE.bin)
src/FK1_Parser/
  log_format.py             wire format (structs, IDs, sentinels)
  reader.py                 4096-B blocks -> records, seq gap audit
  can_decoder.py            Sevcon TPDO1-4 and IVT-S results (mirror of the C parsers)
  decoders.py               one decoder per record -> CSV rows
  convert.py                streams rows into the CSV files
  main.py                   argument parsing and summary
tests/                      pytest: layouts vs the C header, synthetic .bin end to end
```
