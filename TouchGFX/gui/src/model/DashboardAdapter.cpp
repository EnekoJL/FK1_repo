#ifndef SIMULATOR   // target only: the simulator has no firmware, it uses DemoDataSource

#include <gui/model/DashboardAdapter.hpp>
#include <string.h>

extern "C"
{
#include "AMS_DataStructs.h"
#include "AMS_task_config.h"   /* FEATURE_SIM_DATA_ENABLE */
#include "Middleware/AMS_DataBroker.h"
#include "Middleware/AMS_BMS_Task.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Middleware/AMS_UiEvents.h"
}

/* Compile-time check that the GUI and the firmware agree on the pack. */
static_assert(DASHBOARD_CELL_COUNT == BMS_TOTAL_CELLS, "DASHBOARD_CELL_COUNT != BMS_TOTAL_CELLS");
static_assert(DASHBOARD_PACK_NTC_COUNT == BMS_NTC_PACK_COUNT, "DASHBOARD_PACK_NTC_COUNT != BMS_NTC_PACK_COUNT");
static_assert(DASHBOARD_TEMP_ERROR_cC == BMS_NTC_ERROR_SENTINEL_cC, "NTC error sentinel mismatch");
static_assert(DASHBOARD_BMS_FAULT_CELL_VOLTAGE == BMS_FAULT_CELL_VOLTAGE, "fault bit mismatch");
static_assert(DASHBOARD_BMS_FAULT_CELL_TEMP == BMS_FAULT_CELL_TEMP, "fault bit mismatch");
static_assert(DASHBOARD_BMS_FAULT_SAFETY_OPEN == BMS_FAULT_SAFETY_OPEN, "fault bit mismatch");
static_assert(DASHBOARD_FILE_ROWS == LOG_FILE_LIST_MAX, "DASHBOARD_FILE_ROWS != LOG_FILE_LIST_MAX");
static_assert((int)DASHBOARD_FILE_DURATION_NONE == (int)LOG_FILE_DURATION_NONE, "duration kind mismatch");
static_assert((int)DASHBOARD_FILE_DURATION_ESTIMATED == (int)LOG_FILE_DURATION_ESTIMATED, "duration kind mismatch");
static_assert((int)DASHBOARD_FILE_DURATION_EXACT == (int)LOG_FILE_DURATION_EXACT, "duration kind mismatch");

namespace
{
/** Persistent: a domain busy this frame keeps its previous copy. */
AMS_Data_t s_broker;
/** Static: ~170 B, kept off the GUI task stack. */
LogFileList_t s_files;

void copyPowertrain(const AMS_Powertrain_Data_t& in, DashboardPowertrain_t& out)
{
    out.i32_inverter_rpm = in.i32_inverter_rpm;
    out.i32_heatsink_temp_cC = in.i32_heatsink_temp_cC;
    out.i16_throttle_percent_x10 = in.i16_throttle_percent_x10;
    out.i32_torque_demand_mNm = in.i32_torque_demand_mNm;
    out.i32_actual_torque_mNm = in.i32_actual_torque_mNm;
    out.i32_motor_current_rms_mA = in.i32_motor_current_rms_mA;
    out.i32_motor_temp_cC = in.i32_motor_temp_cC;
    out.ui32_battery_voltage_mV = in.ui32_battery_voltage_mV;
    out.i32_inverter_battery_current_mA = in.i32_inverter_battery_current_mA;
    out.i32_target_id_mA = in.i32_target_id_mA;
    out.i32_id_mA = in.i32_id_mA;
    out.i32_target_iq_mA = in.i32_target_iq_mA;
    out.i32_iq_mA = in.i32_iq_mA;
    out.i32_ud_mV = in.i32_ud_mV;
    out.i32_uq_mV = in.i32_uq_mV;
}

void copyBms(const AMS_BMS_Data_t& in, const AMS_ThermalStats_t& thermal, DashboardData_t& out)
{
    DashboardBms_t& bms = out.bms;
    bms.ui32_pack_voltage_mV = in.ui32_pack_voltage_mV;
    bms.ui16_soc_percent_x10 = in.ui16_soc_percent_x10;
    bms.ui32_fault_flags = in.ui32_fault_flags;
    bms.ui16_pec_errors = in.ui16_pec_errors;
    bms.cell_stats.ui16_min_mV = in.cell_stats.ui16_min_mV;
    bms.cell_stats.ui16_max_mV = in.cell_stats.ui16_max_mV;
    bms.cell_stats.ui16_mean_mV = in.cell_stats.ui16_mean_mV;
    bms.cell_stats.ui8_min_cell_id = in.cell_stats.ui8_min_cell_id;
    bms.cell_stats.ui8_max_cell_id = in.cell_stats.ui8_max_cell_id;
    memcpy(bms.ui16_cell_mV, in.ui16_cell_mV, sizeof(bms.ui16_cell_mV));
    memcpy(bms.i16_pack_ntc_cC, in.i16_pack_ntc_cC, sizeof(bms.i16_pack_ntc_cC));

    out.thermal.i16_max_cell_temp_cC = thermal.i16_max_cell_temp_cC;
    out.thermal.i16_min_cell_temp_cC = thermal.i16_min_cell_temp_cC;
    out.thermal.i16_avg_cell_temp_cC = thermal.i16_avg_cell_temp_cC;
    out.thermal.ui8_hottest_cell_id = thermal.ui8_hottest_cell_id;
}

void copyGps(const GPS_Data_t& in, DashboardGps_t& out)
{
    out.b_fix_valid = in.b_fix_valid;
    out.i32_vel_kmh_x1000 = in.i32_vel_kmh_x1000;
    out.ui8_hour = in.ui8_hour;
    out.ui8_minute = in.ui8_minute;
    out.ui8_second = in.ui8_second;
}

void readFiles(DashboardFiles_t& out)
{
    vd_Logger_GetFileList(&s_files);
    out.ui8_count = s_files.ui8_count;
    out.ui16_total_files = s_files.ui16_total_files;
    for (uint8_t i = 0; i < DASHBOARD_FILE_ROWS; i++)
    {
        const LogFileEntry_t& in = s_files.entries[i];
        DashboardFile_t& file = out.entries[i];
        file.b_has_time = in.b_has_time;
        file.b_recording = in.b_recording;
        file.e_duration = in.e_duration;
        file.ui8_month = in.ui8_month;
        file.ui8_day = in.ui8_day;
        file.ui8_hour = in.ui8_hour;
        file.ui8_minute = in.ui8_minute;
        file.ui8_second = in.ui8_second;
        file.ui16_year = in.ui16_year;
        file.ui16_index = in.ui16_index;
        file.ui32_size_B = in.ui32_size_B;
        file.ui32_duration_s = in.ui32_duration_s;
    }
}

void copyFreshness(const AMS_Safety_Flags_t& in, DashboardFreshness_t& out)
{
    out.b_powertrain_data_fresh = in.b_powertrain_data_fresh;
    out.b_bms_data_fresh = in.b_bms_data_fresh;
    out.b_adc_data_fresh = in.b_adc_data_fresh;
    out.b_vehicle_data_fresh = in.b_vehicle_data_fresh;
    out.b_gps_data_fresh = in.b_gps_data_fresh;
}

void readSystem(DashboardSystem_t& out)
{
    out.b_bms_safety_ok = b_BMS_IsSafetyOutputOk();
    out.b_record_armed = b_UiEvents_IsRecordArmed();
    out.b_recording = b_Logger_IsRecording();
    out.ui8_sd_write_errors = ui8_Logger_GetWriteErrors();
    out.ui32_sd_dropped_records = ui32_Logger_GetDroppedRecords();
    out.b_sim_data = (FEATURE_SIM_DATA_ENABLE != 0);
}
} // namespace

void DashboardAdapter::read(DashboardData_t& out)
{
    (void)b_Broker_TryGet_AllData(&s_broker);   // busy domains keep their last copy

    copyPowertrain(s_broker.powertrain, out.powertrain);
    copyBms(s_broker.bms, s_broker.battery_stats.thermal, out);
    out.sensors.i32_mcu_temp_cC = s_broker.sensors.i32_mcu_temp_cC;
    out.sensors.ui32_battery_12v_mV = s_broker.vehicle.ui32_battery_12v_mV;
    copyGps(s_broker.gps, out.gps);
    readSystem(out.system);
    readFiles(out.files);
    copyFreshness(s_broker.safety, out.fresh);
}

uint32_t DashboardAdapter::getNextPageCount()
{
    return ui32_UiEvents_GetNextPageCount();
}

#endif // SIMULATOR
