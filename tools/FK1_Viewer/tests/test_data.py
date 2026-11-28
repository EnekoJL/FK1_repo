"""CSV -> channel arrays: TPDO split, NaN rules, derived power, cache."""

import numpy as np
import pytest

from FK1_Viewer.data import build_from_csvs, load_session, read_table
from FK1_Viewer.store import Store
from conftest import FRAME_PERIOD_MS, NO_FIX_GPS, SPIKE_FRAME


@pytest.fixture
def session_dir(logs_root, make_bin):
    with open(make_bin(), "rb") as handle:
        sid, _ = Store(logs_root).create("20260101_100004.bin", handle)
    return logs_root / sid


def test_rpm_only_from_tpdo2_rows(session_dir):
    data = build_from_csvs(session_dir)
    rpm = data.channels["inverter.rpm"]
    assert len(rpm.t) == 500
    assert np.allclose(np.diff(rpm.t), FRAME_PERIOD_MS / 1000.0, atol=1e-3)
    assert rpm.v.max() == 6500 and rpm.v[SPIKE_FRAME] == 6500
    assert len(data.channels["inverter.heatsink_temp_C"].t) == 500
    assert data.channels["inverter.heatsink_temp_C"].v[0] == pytest.approx(45.0)


def test_derived_power_and_battery(session_dir):
    data = build_from_csvs(session_dir)
    assert data.channels["inverter.power_kW"].v[0] == pytest.approx(90.0 * 50.0 / 1000.0)


def test_gps_speed_masked_without_fix_and_track(session_dir):
    data = build_from_csvs(session_dir)
    speed = data.channels["gps.speed_kmh"].v
    assert np.isnan(speed[:NO_FIX_GPS]).all() and np.isfinite(speed[NO_FIX_GPS:]).all()
    assert len(data.track_t) == len(speed) - NO_FIX_GPS
    assert data.track_lat[0] == pytest.approx(41.47005)


def test_empty_cells_are_nan_and_empty_columns_unavailable(session_dir):
    data = build_from_csvs(session_dir)
    assert np.isnan(data.channels["bms.ntc_3_C"].v).all()
    assert not data.channels["bms.ntc_3_C"].available
    assert data.channels["bms.ntc_1_C"].available
    assert not data.channels["adc.coolant_inlet_C"].available
    assert "gps.utc_iso" not in data.channels and "inverter.tpdo" not in data.channels


def test_hex_columns_are_numbers(tmp_path):
    p = tmp_path / "bms_status.csv"
    p.write_text("seq,timestamp_ms,time_s,fault_flags,faults,pec_errors\n1,10,0.0,0x00000005,CELL_VOLTAGE|SAFETY_OPEN,0\n")
    cols = read_table(p)
    assert cols["fault_flags"][0] == 5 and "faults" not in cols


def test_cache_gives_the_same_data(session_dir):
    first = load_session(session_dir)
    assert (session_dir / ".cache" / "arrays.npz").is_file()
    second = load_session(session_dir)
    assert first.channels.keys() == second.channels.keys()
    for cid in first.channels:
        assert np.array_equal(first.channels[cid].t, second.channels[cid].t)
        assert np.array_equal(first.channels[cid].v, second.channels[cid].v, equal_nan=True)
    assert np.array_equal(first.track_lon, second.track_lon)
    assert first.duration_s == second.duration_s
