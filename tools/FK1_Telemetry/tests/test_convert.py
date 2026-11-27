"""End to end on synthetic files: records packed exactly like the firmware
logger does (8-byte header + payload, 4096-byte blocks, zero tail)."""

import csv
import struct
from pathlib import Path

import pytest

from FK1_Parser import log_format as fmt
from FK1_Parser.convert import convert
from FK1_Parser.main import main


class LogWriter:
    """Builds a .bin the way AMS_log_buffer.c fills its blocks."""

    def __init__(self) -> None:
        self.blocks = []
        self.block = bytearray()
        self.seq = 0

    def add(self, source: int, payload: bytes, t_ms: int, seq: int = None) -> None:
        record = fmt.HEADER.pack(t_ms, self.seq if seq is None else seq, source, len(payload)) + payload
        if len(self.block) + len(record) > fmt.LOG_BLOCK_SIZE_B:
            self._seal()
        self.block += record
        self.seq = ((self.seq if seq is None else seq) + 1) & 0xFFFF

    def _seal(self) -> None:
        self.blocks.append(bytes(self.block) + bytes(fmt.LOG_BLOCK_SIZE_B - len(self.block)))
        self.block = bytearray()

    def save(self, path: Path) -> Path:
        if self.block:
            self._seal()
        path.write_bytes(b"".join(self.blocks))
        return path


def _header(flags: int = 0) -> bytes:
    return fmt.FILE_HEADER.pack(3, 4, 4096, 0, 1, 0, flags)


def _read(path: Path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def _can(can_id: int, data: bytes) -> bytes:
    return fmt.CAN.pack(can_id, len(data), data.ljust(8, b"\0"))


@pytest.fixture
def session(tmp_path):
    w = LogWriter()
    w.add(fmt.LogSourceId.FILE_HEADER, _header(fmt.BUILD_FLAG_SIM_DATA), 5000)
    gps = fmt.GPS.pack(41470123, -4990456, 124987, 36_001_250, 9050, 2026, 1, 1, 1)
    w.add(fmt.LogSourceId.GPS_RMC, gps, 5010)
    adc = fmt.ADC.pack(2780, 0, 0, 0, 3301, 3825, fmt.TEMP_ERROR_CC, fmt.TEMP_ERROR_CC, 13076, 0, 0)
    w.add(fmt.LogSourceId.SENSORS_ADC, adc, 5020)
    cells = [4100 + i for i in range(28)]
    cells[6] = 3990
    ntcs = [2512, 2600, fmt.TEMP_ERROR_CC, 2550, 2490] + [fmt.TEMP_ERROR_CC] * 5
    bms = fmt.BMS.pack(*cells, *ntcs, fmt.TEMP_ERROR_CC, fmt.TEMP_ERROR_CC)
    w.add(fmt.LogSourceId.BMS_SPI, bms, 5030)
    # Sevcon TPDO2: 5208 rpm, demand 60 Nm (960 / 16), actual -12.5 Nm (-200 / 16)
    w.add(fmt.LogSourceId.CAN_INVERTER, _can(0x281, struct.pack("<ihh", 5208, 960, -200)), 5040)
    # Sevcon TPDO4: throttle Q15 0.5 -> 50 %, speed 125 km/h (2000 / 16)
    w.add(fmt.LogSourceId.CAN_INVERTER, _can(0x481, struct.pack("<hhhh", 16, 32, 16384, 2000)), 5041)
    # IVT-S current -301.234 A, counter 5, then counter 7 (one frame lost)
    w.add(fmt.LogSourceId.CAN_INVERTER, _can(0x521, bytes([0x00, 0x05]) + struct.pack(">i", -301234)), 5042)
    w.add(fmt.LogSourceId.CAN_INVERTER, _can(0x521, bytes([0x00, 0x07]) + struct.pack(">i", 1500)), 5062)
    w.add(fmt.LogSourceId.CAN_INVERTER, _can(0x525, bytes([0x04, 0x00]) + struct.pack(">i", 287)), 5063)
    w.add(fmt.LogSourceId.LOGGER_STATS, fmt.LOGGER_STATS.pack(0, 12, 40, 0, 1, 0), 6000)
    path = w.save(tmp_path / "20260101_100000.bin")
    return path, convert(path, tmp_path / "out")


def test_file_header_says_simulated(session):
    _, result = session
    assert result.sim_data
    assert result.file_header["fw_version"] == "0.1.0"
    assert result.audit.records == 10
    assert not result.audit.seq_gaps


def test_gps_csv(session):
    path, _ = session
    (row,) = _read(path.parent / "out/gps.csv")
    assert row["utc_iso"] == "2026-01-01T10:00:01.250Z"
    assert row["latitude"] == "41.470123"
    assert row["longitude"] == "-4.990456"
    assert float(row["speed_kmh"]) == pytest.approx(124.987)
    assert float(row["course_deg"]) == pytest.approx(90.5)
    assert row["time_s"] == "0.010"   # since the first record of the file


def test_adc_csv_sentinel_is_an_empty_cell(session):
    path, _ = session
    (row,) = _read(path.parent / "out/adc.csv")
    assert float(row["battery_12v_V"]) == pytest.approx(13.076)
    assert float(row["mcu_temp_C"]) == pytest.approx(38.25)
    assert row["coolant_inlet_C"] == ""


def test_bms_csv_cells_ntcs_and_stats(session):
    path, _ = session
    (row,) = _read(path.parent / "out/bms.csv")
    assert row["cell_07_V"] == "3.99"
    assert row["cell_min_id"] == "7"
    assert row["cell_max_id"] == "28"
    assert float(row["pack_V"]) == pytest.approx((sum(4100 + i for i in range(28)) - 4106 + 3990) / 1000)
    assert row["ntc_3_C"] == ""             # open NTC
    assert float(row["ntc_max_C"]) == pytest.approx(26.0)
    assert row["balance_ntc_C"] == ""
    assert "ntc_6_C" not in row             # only the 5 real NTCs


def test_can_frames_raw_and_decoded(session):
    path, result = session
    raw = _read(path.parent / "out/can_raw.csv")
    assert [r["can_id"] for r in raw] == ["0x281", "0x481", "0x521", "0x521", "0x525"]
    assert raw[2]["data"] == "00 05 FF FB 67 4E"

    inv = _read(path.parent / "out/inverter.csv")
    assert len(inv) == 2
    assert inv[0]["rpm"] == "5208"
    assert float(inv[0]["torque_demand_Nm"]) == 60.0
    assert float(inv[0]["torque_actual_Nm"]) == -12.5
    assert inv[1]["rpm"] == "5208"          # accumulated: TPDO4 row keeps TPDO2 values
    assert float(inv[1]["throttle_pct"]) == pytest.approx(50.0, abs=0.01)
    assert float(inv[1]["vehicle_speed_kmh"]) == 125.0

    ivt = _read(path.parent / "out/ivt.csv")
    assert float(ivt[0]["pack_current_A"]) == pytest.approx(-301.234)
    assert ivt[1]["frames_lost"] == "1"     # counter 5 -> 7
    assert float(ivt[2]["sensor_temp_C"]) == pytest.approx(28.7)
    assert float(ivt[2]["pack_current_A"]) == pytest.approx(1.5)   # rides along
    assert result.rows_per_table["can_raw"] == 5


def test_empty_tables_leave_no_file(session):
    path, _ = session
    assert not (path.parent / "out/pump.csv").exists()


def test_seq_gap_is_reported_as_lost_records(tmp_path):
    w = LogWriter()
    w.add(fmt.LogSourceId.FILE_HEADER, _header(), 0, seq=0)
    w.add(fmt.LogSourceId.LOGGER_STATS, fmt.LOGGER_STATS.pack(3, 0, 0, 0, 3, 0), 10, seq=4)   # 1..3 dropped
    result = convert(w.save(tmp_path / "gap.bin"), tmp_path / "out")
    assert result.audit.seq_gaps == [(0, 4)]
    assert result.audit.lost_records == 3
    assert not result.sim_data


def test_records_continue_across_blocks(tmp_path):
    w = LogWriter()
    w.add(fmt.LogSourceId.FILE_HEADER, _header(), 0)
    gps = fmt.GPS.pack(0, 0, 0, 0, 0, 2026, 1, 1, 1)
    for i in range(400):                    # 400 x 31 B > 3 blocks
        w.add(fmt.LogSourceId.GPS_RMC, gps, 100 * i)
    result = convert(w.save(tmp_path / "multi.bin"), tmp_path / "out")
    assert result.audit.blocks == 4
    assert result.rows_per_table["gps"] == 400
    assert not result.audit.seq_gaps


def test_short_payload_is_counted_not_fatal(tmp_path):
    w = LogWriter()
    w.add(fmt.LogSourceId.FILE_HEADER, _header(), 0)
    w.add(fmt.LogSourceId.GPS_RMC, b"\x01\x02", 10)
    w.add(0x77, b"\x00", 20)
    result = convert(w.save(tmp_path / "bad.bin"), tmp_path / "out")
    assert result.decode_errors == 1
    assert result.unknown_sources == {0x77: 1}


def test_cli_writes_next_to_the_bin_and_prints_the_sim_warning(session, capsys):
    path, _ = session
    assert main(["-i", str(path)]) == 0
    out = capsys.readouterr().out
    assert "SIMULATED DATA" in out
    assert (path.with_suffix("") / "bms.csv").is_file()
    assert main(["-i", str(path.parent / "missing.bin")]) == 1
