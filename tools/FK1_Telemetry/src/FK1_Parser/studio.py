"""FK1 CSVs -> the 3 companion CSVs of AMS Telemetry Studio (web viewer).

AMS_GitHub tools/AMS_Telemetry (`python3 run.py`, browser on :8000) reads
only the GPS from a .bin; battery, inverter and ADC charts come from CSVs with
its own names and columns. Drop the .bin TOGETHER with these 3 files (multi-file
upload): dropped alone, the Studio fills those charts with its bundled
Motorland sample CSVs, which are not FK1 data.

  adc_sensors.csv    timestamp_ms, 12 V, MCU temperature (no suspension on FK1: 0)
  bms_battery.csv    timestamp_ms, pack V, pack current (Sevcon TPDO3 battery
                     current, + = discharge), SOC (not measured: 0), cell min / max,
                     hottest NTC
  inverter_can.csv   timestamp_ms, rpm, motor temperature, inverter (heatsink)
                     temperature, actual torque; decimated to 50 Hz

The Studio drops a row if any of its columns is not a number, so missing
values are written as 0 (open NTC, sensor not fitted) or the row is skipped.
"""

import csv
from pathlib import Path
from typing import Dict, Iterator, List, Optional

STUDIO_DIR_NAME = "studio"
INVERTER_PERIOD_MS = 20   # Studio sample data runs at 50 Hz; FK1 logs ~200 rows/s

ADC_COLUMNS = ["timestamp_ms", "susp_front_mm", "susp_rear_mm", "susp_front_mv", "susp_rear_mv",
               "batt_12v_v", "batt_12v_mv", "mcu_temp_c"]
BMS_COLUMNS = ["timestamp_ms", "pack_voltage_v", "pack_current_a", "soc_percent",
               "cell_min_v", "cell_max_v", "cell_temp_max_c"]
INVERTER_COLUMNS = ["timestamp_ms", "motor_rpm", "motor_temp_c", "inverter_temp_c", "torque_nm"]


def _rows(path: Path) -> Iterator[Dict[str, str]]:
    if not path.is_file():
        return
    with open(path, newline="", encoding="utf-8") as handle:
        yield from csv.DictReader(handle)


def _num(text: Optional[str]) -> Optional[float]:
    try:
        return float(text) if text not in (None, "") else None
    except ValueError:
        return None


def _write(path: Path, columns: List[str], rows: List[Dict[str, object]]) -> Optional[Path]:
    if not rows:
        return None
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns)
        writer.writeheader()
        writer.writerows(rows)
    return path


def _adc_rows(csv_dir: Path) -> List[Dict[str, object]]:
    out = []
    for r in _rows(csv_dir / "adc.csv"):
        v12 = _num(r.get("battery_12v_V"))
        if v12 is None:
            continue
        out.append({"timestamp_ms": r["timestamp_ms"], "susp_front_mm": 0, "susp_rear_mm": 0,
                    "susp_front_mv": 0, "susp_rear_mv": 0, "batt_12v_v": v12,
                    "batt_12v_mv": round(v12 * 1000), "mcu_temp_c": _num(r.get("mcu_temp_C")) or 0})
    return out


def _battery_current_steps(csv_dir: Path) -> List[tuple]:
    """(timestamp_ms, A) each time the Sevcon battery current is known."""
    steps = []
    for r in _rows(csv_dir / "inverter.csv"):
        amps = _num(r.get("inverter_battery_current_A"))
        if amps is not None:
            steps.append((int(r["timestamp_ms"]), amps))
    return steps


def _bms_rows(csv_dir: Path) -> List[Dict[str, object]]:
    current = _battery_current_steps(csv_dir)
    idx, last_amps = 0, 0.0
    out = []
    for r in _rows(csv_dir / "bms.csv"):
        pack = _num(r.get("pack_V"))
        if pack is None:
            continue
        t_ms = int(r["timestamp_ms"])
        while idx < len(current) and current[idx][0] <= t_ms:   # last current at or before this sample
            last_amps = current[idx][1]
            idx += 1
        hottest = _num(r.get("ntc_max_C"))   # empty when every NTC is open
        out.append({"timestamp_ms": t_ms, "pack_voltage_v": pack, "pack_current_a": last_amps,
                    "soc_percent": 0, "cell_min_v": _num(r.get("cell_min_V")) or 0,
                    "cell_max_v": _num(r.get("cell_max_V")) or 0,
                    "cell_temp_max_c": hottest if hottest is not None else 0})
    return out


def _inverter_rows(csv_dir: Path) -> List[Dict[str, object]]:
    out = []
    next_ms = None
    for r in _rows(csv_dir / "inverter.csv"):
        rpm = _num(r.get("rpm"))
        if rpm is None:
            continue   # nothing to plot before the first TPDO2
        t_ms = int(r["timestamp_ms"])
        if next_ms is not None and t_ms < next_ms:
            continue
        next_ms = t_ms + INVERTER_PERIOD_MS
        out.append({"timestamp_ms": t_ms, "motor_rpm": int(rpm),
                    "motor_temp_c": _num(r.get("motor_temp_C")) or 0,
                    "inverter_temp_c": _num(r.get("heatsink_temp_C")) or 0,
                    "torque_nm": _num(r.get("torque_actual_Nm")) or 0})
    return out


def write_studio_csvs(csv_dir: Path) -> List[Path]:
    """Reads the FK1 CSVs in csv_dir, writes csv_dir/studio/*.csv. Returns the files written."""
    studio_dir = csv_dir / STUDIO_DIR_NAME
    studio_dir.mkdir(parents=True, exist_ok=True)
    written = [
        _write(studio_dir / "adc_sensors.csv", ADC_COLUMNS, _adc_rows(csv_dir)),
        _write(studio_dir / "bms_battery.csv", BMS_COLUMNS, _bms_rows(csv_dir)),
        _write(studio_dir / "inverter_can.csv", INVERTER_COLUMNS, _inverter_rows(csv_dir)),
    ]
    return [p for p in written if p is not None]
