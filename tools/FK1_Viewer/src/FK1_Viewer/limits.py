"""Warning / alarm limits drawn on the charts and used to colour the HUD.

Same values as the dashboard (TouchGFX/gui/include/gui/model/DashboardLimits.hpp)
plus the BMS_OK trip thresholds (Core/Inc/AMS_BmsConfig.h). tests/test_limits.py
parses both headers and fails if they drift apart.

Each limit applies to the channels matching one of its fnmatch patterns.
amber_hi / red_hi: at or above; amber_lo / red_lo: at or below.
trip_lo / trip_hi: BMS_OK opens beyond them (dotted line, no colouring).
"""

from fnmatch import fnmatch
from typing import Dict, List, Optional

LIMITS: List[Dict[str, object]] = [
    {"name": "rpm", "channels": ["inverter.rpm"], "amber_hi": 4500, "red_hi": 6000},
    {"name": "motor_temp", "channels": ["inverter.motor_temp_C"], "amber_hi": 110.0, "red_hi": 130.0},
    {"name": "heatsink_temp", "channels": ["inverter.heatsink_temp_C"], "amber_hi": 70.0, "red_hi": 80.0},
    {"name": "cell_voltage", "channels": ["bms.cell_*_V"],
     "amber_lo": 3.00, "red_lo": 2.50, "amber_hi": 4.20, "red_hi": 4.25, "trip_lo": 2.70, "trip_hi": 4.30},
    {"name": "cell_temp", "channels": ["bms.ntc_*_C"], "amber_hi": 45.0, "red_hi": 60.0},
    {"name": "pack_voltage", "channels": ["bms.pack_V", "inverter.battery_voltage_V"],
     "red_lo": 70.0, "amber_hi": 117.6, "red_hi": 126.0},
]


def limit_for(channel_id: str) -> Optional[Dict[str, object]]:
    """The limit that applies to a channel, or None."""
    for limit in LIMITS:
        if any(fnmatch(channel_id, pattern) for pattern in limit["channels"]):
            return limit
    return None
