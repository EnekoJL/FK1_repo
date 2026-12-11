"""limits.py must match the dashboard (DashboardLimits.hpp) and the BMS_OK trip (AMS_BmsConfig.h)."""

import re
from pathlib import Path

import pytest

from FK1_Viewer.limits import LIMITS, limit_for

ROOT = Path(__file__).resolve().parents[3]          # Testing_FK1
HPP = ROOT / "TouchGFX/gui/include/gui/model/DashboardLimits.hpp"
BMS = ROOT / "Core/Inc/AMS_BmsConfig.h"


def _defines(path: Path):
    return {m.group(1): float(m.group(2)) for m in
            re.finditer(r"#define\s+(\w+)\s+\(?(-?\d+)u?\)?", path.read_text())}


@pytest.fixture(scope="module")
def c():
    return {**_defines(HPP), **_defines(BMS)}


def _limit(name):
    return next(lim for lim in LIMITS if lim["name"] == name)


def test_rpm_and_temperatures(c):
    assert _limit("rpm")["amber_hi"] == c["DASH_RPM_NOMINAL_rpm"]
    assert _limit("rpm")["red_hi"] == c["DASH_RPM_MAX_rpm"]
    # the dashboard compares whole degrees: FROM n -> n - 0.5, ABOVE n -> n + 0.5 on the raw value
    assert _limit("motor_temp")["amber_hi"] == c["DASH_MOTOR_TEMP_WARN_FROM_C"] - 0.5
    assert _limit("motor_temp")["red_hi"] == c["DASH_MOTOR_TEMP_RED_ABOVE_C"] + 0.5
    assert _limit("heatsink_temp")["amber_hi"] == c["DASH_HEATSINK_TEMP_WARN_ABOVE_C"] + 0.5
    assert _limit("heatsink_temp")["red_hi"] == c["DASH_HEATSINK_TEMP_RED_FROM_C"] - 0.5
    assert _limit("cell_temp")["amber_hi"] == c["DASH_BATT_TEMP_WARN_ABOVE_C"] + 0.5
    assert _limit("cell_temp")["red_hi"] == c["DASH_BATT_TEMP_RED_FROM_C"] - 0.5


def test_cell_and_pack_voltage(c):
    cell = _limit("cell_voltage")
    assert cell["red_lo"] == c["DASH_CELL_END_OF_DISCHARGE_mV"] / 1000
    assert cell["amber_lo"] == c["DASH_CELL_LOW_WARN_mV"] / 1000
    assert cell["amber_hi"] == c["DASH_CELL_CHARGE_LIMIT_mV"] / 1000
    assert cell["red_hi"] == c["DASH_CELL_ABS_MAX_mV"] / 1000
    assert cell["trip_lo"] == c["BMS_SAFETY_CELL_UV_mV"] / 1000
    assert cell["trip_hi"] == c["BMS_SAFETY_CELL_OV_mV"] / 1000
    pack = _limit("pack_voltage")
    assert pack["red_lo"] == c["DASH_PACK_MIN_mV"] / 1000
    assert pack["amber_hi"] == c["DASH_PACK_FULL_mV"] / 1000
    assert pack["red_hi"] == c["DASH_PACK_REGULATION_MAX_mV"] / 1000


def test_limit_for_matches_patterns():
    assert limit_for("bms.cell_min_V")["name"] == "cell_voltage"
    assert limit_for("bms.cell_17_V")["name"] == "cell_voltage"
    assert limit_for("bms.ntc_max_C")["name"] == "cell_temp"
    assert limit_for("inverter.id_A") is None
