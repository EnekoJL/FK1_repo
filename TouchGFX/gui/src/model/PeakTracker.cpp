#include <gui/model/PeakTracker.hpp>
#include <string.h>

namespace
{
void keepMax(DashboardPeak_t& peak, int32_t value, uint8_t id = 0u)
{
    if (!peak.b_valid || value > peak.i32_value)
    {
        peak.b_valid = true;
        peak.i32_value = value;
        peak.ui8_id = id;
    }
}

void keepMin(DashboardPeak_t& peak, int32_t value, uint8_t id = 0u)
{
    if (!peak.b_valid || value < peak.i32_value)
    {
        peak.b_valid = true;
        peak.i32_value = value;
        peak.ui8_id = id;
    }
}

/** Largest magnitude, sign kept (Id is negative in field weakening, Iq in regen). */
void keepPeakAbs(DashboardPeak_t& peak, int32_t value)
{
    const int32_t magnitude = (value < 0) ? -value : value;
    const int32_t shown = (peak.i32_value < 0) ? -peak.i32_value : peak.i32_value;
    if (!peak.b_valid || magnitude > shown)
    {
        peak.b_valid = true;
        peak.i32_value = value;
    }
}
} // namespace

PeakTracker::PeakTracker()
    : safetyWasOk(false)
{
    memset(&peaks, 0, sizeof(peaks));
}

void PeakTracker::update(DashboardData_t& data)
{
    updateBms(data);
    updatePowertrain(data);
    updateOthers(data);
    data.peaks = peaks;
}

void PeakTracker::updateBms(const DashboardData_t& data)
{
    if (!data.fresh.b_bms_data_fresh)
    {
        return;
    }
    const DashboardBms_t& bms = data.bms;
    keepMax(peaks.pack_voltage_max_mV, (int32_t)bms.ui32_pack_voltage_mV);
    keepMin(peaks.pack_voltage_min_mV, (int32_t)bms.ui32_pack_voltage_mV);
    keepMax(peaks.cell_max_mV, bms.cell_stats.ui16_max_mV, bms.cell_stats.ui8_max_cell_id);
    keepMin(peaks.cell_min_mV, bms.cell_stats.ui16_min_mV, bms.cell_stats.ui8_min_cell_id);
    keepMax(peaks.cell_delta_max_mV, (int32_t)bms.cell_stats.ui16_max_mV - (int32_t)bms.cell_stats.ui16_min_mV);
    if (data.thermal.i16_max_cell_temp_cC != DASHBOARD_TEMP_ERROR_cC)
    {
        keepMax(peaks.pack_temp_max_cC, data.thermal.i16_max_cell_temp_cC, data.thermal.ui8_hottest_cell_id);
    }
}

void PeakTracker::updatePowertrain(const DashboardData_t& data)
{
    if (!data.fresh.b_powertrain_data_fresh)
    {
        return;
    }
    const DashboardPowertrain_t& pt = data.powertrain;
    keepMax(peaks.rpm_max, pt.i32_inverter_rpm);
    keepMax(peaks.torque_max_mNm, pt.i32_actual_torque_mNm);
    keepMax(peaks.motor_current_max_mA, pt.i32_motor_current_rms_mA);
    if (pt.i32_motor_temp_cC != DASHBOARD_TEMP_ERROR_cC)
    {
        keepMax(peaks.motor_temp_max_cC, pt.i32_motor_temp_cC);
    }
    if (pt.i32_heatsink_temp_cC != DASHBOARD_TEMP_ERROR_cC)
    {
        keepMax(peaks.heatsink_temp_max_cC, pt.i32_heatsink_temp_cC);
    }
    keepPeakAbs(peaks.id_peak_mA, pt.i32_id_mA);
    keepPeakAbs(peaks.iq_peak_mA, pt.i32_iq_mA);

    const int32_t current_mA = pt.i32_inverter_battery_current_mA;
    // mV x mA = uW; / 1 000 000 = W
    const int32_t power_W = (int32_t)((int64_t)pt.ui32_battery_voltage_mV * current_mA / 1000000);
    keepMax(peaks.battery_current_max_mA, current_mA);
    keepMax(peaks.power_max_W, power_W);
    if (current_mA < 0)
    {
        keepMin(peaks.regen_current_max_mA, current_mA);
    }
    if (power_W < 0)
    {
        keepMin(peaks.regen_power_max_W, power_W);
    }
}

void PeakTracker::updateOthers(const DashboardData_t& data)
{
    if (data.fresh.b_gps_data_fresh && data.gps.b_fix_valid)
    {
        keepMax(peaks.speed_max_kmh_x1000, data.gps.i32_vel_kmh_x1000);
    }
    if (data.fresh.b_vehicle_data_fresh)
    {
        keepMin(peaks.battery_12v_min_mV, (int32_t)data.sensors.ui32_battery_12v_mV);
    }
    // BMS_OK is LOW at boot until the first good BMS read: count only openings
    // after it has been HIGH once.
    if (safetyWasOk && !data.system.b_bms_safety_ok)
    {
        peaks.ui32_bms_ok_open_count++;
    }
    safetyWasOk = data.system.b_bms_safety_ok;
}
