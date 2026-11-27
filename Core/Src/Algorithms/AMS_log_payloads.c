/**
 * @file    AMS_log_payloads.c
 * @brief   Converters from Broker/domain structs to SD event-log payloads.
 *          See AMS_log_payloads.h.
 */
#include "Algorithms/AMS_log_payloads.h"
#include "AMS_Version.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

LogPayloadGps_t LogPayload_FromGps(const GPS_Data_t *p_gps)
{
    LogPayloadGps_t payload = {0};

    if (p_gps == NULL) {
        return payload;
    }

    payload.i32_latitude_udeg       = p_gps->i32_latitude_udeg;
    payload.i32_longitude_udeg      = p_gps->i32_longitude_udeg;
    payload.i32_vel_kmh_x1000       = p_gps->i32_vel_kmh_x1000;
    payload.ui32_utc_time_of_day_ms = ((uint32_t)p_gps->ui8_hour   * 3600000U) +
                                      ((uint32_t)p_gps->ui8_minute * 60000U) +
                                      ((uint32_t)p_gps->ui8_second * 1000U) +
                                      (uint32_t)p_gps->ui16_millisecond;
    payload.ui16_course_cdeg        = p_gps->ui16_course_cdeg;
    payload.ui16_year               = p_gps->ui16_year;
    payload.ui8_month               = p_gps->ui8_month;
    payload.ui8_day                 = p_gps->ui8_day;
    payload.ui8_fix_valid           = p_gps->b_fix_valid ? 1U : 0U;
    return payload;
}

LogPayloadCan_t LogPayload_FromCan(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc)
{
    LogPayloadCan_t payload = {0};

    payload.ui16_can_id = (uint16_t)(ui32_id & 0x7FFU);
    if (p_data == NULL) {
        return payload;
    }
    payload.ui8_dlc = (ui8_dlc > 8U) ? 8U : ui8_dlc;
    (void)memcpy(payload.aui8_data, p_data, payload.ui8_dlc);
    return payload;
}

bool b_LogPayload_FormatFilename(const GPS_Data_t *p_gps, uint16_t ui16_collision_idx, char *s_out_filename, uint8_t ui8_max_len)
{
    if ((s_out_filename == NULL) || (ui8_max_len == 0U)) {
        return false;
    }

    const bool b_valid_date = (p_gps != NULL) &&
                              (p_gps->ui16_year >= 2024U) &&
                              (p_gps->ui8_month >= 1U) && (p_gps->ui8_month <= 12U) &&
                              (p_gps->ui8_day >= 1U) && (p_gps->ui8_day <= 31U) &&
                              (p_gps->ui8_hour <= 23U) &&
                              (p_gps->ui8_minute <= 59U) &&
                              (p_gps->ui8_second <= 59U);

    int i_written = 0;
    if (b_valid_date) {
        if (ui16_collision_idx == 0U) {
            i_written = snprintf(s_out_filename, (size_t)ui8_max_len,
                                 "%04u%02u%02u_%02u%02u%02u.bin",
                                 (unsigned)p_gps->ui16_year,
                                 (unsigned)p_gps->ui8_month,
                                 (unsigned)p_gps->ui8_day,
                                 (unsigned)p_gps->ui8_hour,
                                 (unsigned)p_gps->ui8_minute,
                                 (unsigned)p_gps->ui8_second);
        } else {
            i_written = snprintf(s_out_filename, (size_t)ui8_max_len,
                                 "%04u%02u%02u_%02u%02u%02u_%u.bin",
                                 (unsigned)p_gps->ui16_year,
                                 (unsigned)p_gps->ui8_month,
                                 (unsigned)p_gps->ui8_day,
                                 (unsigned)p_gps->ui8_hour,
                                 (unsigned)p_gps->ui8_minute,
                                 (unsigned)p_gps->ui8_second,
                                 (unsigned)ui16_collision_idx);
        }
    } else {
        i_written = snprintf(s_out_filename, (size_t)ui8_max_len,
                             "session_%03u.bin",
                             (unsigned)ui16_collision_idx);
    }

    if ((i_written < 0) || ((size_t)i_written >= (size_t)ui8_max_len)) {
        s_out_filename[0] = '\0';
        return false;
    }

    return true;
}

LogPayloadBms_t LogPayload_FromBms(const AMS_BMS_Data_t *p_bms)
{
    LogPayloadBms_t out = {0};
    if (p_bms == NULL) {
        return out;
    }
    memcpy(out.aui16_cell_mV,   p_bms->ui16_cell_mV,    sizeof(out.aui16_cell_mV));
    for (uint8_t i = 0u; i < LOG_BMS_PACK_NTC_SLOTS; i++) {
        out.ai16_pack_ntc_cC[i] = (i < BMS_NTC_PACK_COUNT) ? p_bms->i16_pack_ntc_cC[i]
                                                           : BMS_NTC_ERROR_SENTINEL_cC;
    }
    out.i16_balance_ntc_cC  = p_bms->i16_balance_ntc_cC;
    out.i16_critical_ntc_cC = p_bms->i16_critical_ntc_cC;
    return out;
}

static uint16_t prv_sat_u16(uint32_t ui32_value)
{
    return (ui32_value > (uint32_t)UINT16_MAX) ? UINT16_MAX : (uint16_t)ui32_value;
}

static int16_t prv_sat_i16(int32_t i32_value)
{
    if (i32_value > (int32_t)INT16_MAX) {
        return INT16_MAX;
    }
    if (i32_value < (int32_t)INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)i32_value;
}

LogPayloadAdc_t LogPayload_FromAdc(const AMS_ADC_Data_t *p_adc, const Vehicle_Data_t *p_vehicle)
{
    LogPayloadAdc_t out = {0};
    if (p_adc != NULL) {
        out.ui16_batt_12v_pin_mV  = prv_sat_u16(p_adc->ui32_voltage_adc1_mV);
        out.ui16_susp_1_pin_mV    = prv_sat_u16(p_adc->ui32_voltage_adc2_ch1_mV);
        out.ui16_susp_2_pin_mV    = prv_sat_u16(p_adc->ui32_voltage_adc2_ch2_mV);
        out.ui16_pump_pot_mV      = prv_sat_u16(p_adc->ui32_pump_pot_mV);
        out.ui16_vdda_mV          = prv_sat_u16(p_adc->ui32_vdda_actual_mV);
        out.i16_mcu_temp_cC       = prv_sat_i16(p_adc->i32_mcu_temp_cC);
        out.i16_coolant_inlet_cC  = p_adc->i16_coolant_inlet_cC;
        out.i16_coolant_outlet_cC = p_adc->i16_coolant_outlet_cC;
    }
    if (p_vehicle != NULL) {
        out.ui16_battery_12v_mV    = prv_sat_u16(p_vehicle->ui32_battery_12v_mV);
        out.ui16_susp_travel_1_dmm = prv_sat_u16(p_vehicle->ui32_susp_travel_1_dmm);
        out.ui16_susp_travel_2_dmm = prv_sat_u16(p_vehicle->ui32_susp_travel_2_dmm);
    }
    return out;
}

LogPayloadSuspension_t LogPayload_FromSuspension(const Vehicle_Data_t *p_vehicle)
{
    LogPayloadSuspension_t out = {0};
    if (p_vehicle == NULL) {
        return out;
    }
    out.ui16_susp_travel_1_dmm = prv_sat_u16(p_vehicle->ui32_susp_travel_1_dmm);
    out.ui16_susp_travel_2_dmm = prv_sat_u16(p_vehicle->ui32_susp_travel_2_dmm);
    return out;
}

LogPayloadGpsStatus_t LogPayload_FromGpsStatus(const GPS_Data_t *p_gps)
{
    LogPayloadGpsStatus_t out = {0};
    if (p_gps == NULL) {
        return out;
    }
    out.ui32_lost_fix_count     = p_gps->ui32_lost_fix_count;
    out.ui32_current_no_fix_ms  = p_gps->ui32_current_no_fix_ms;
    out.ui32_no_fix_duration_ms = p_gps->ui32_no_fix_duration_ms;
    out.ui32_last_fix_tick_ms   = p_gps->ui32_last_fix_tick_ms;
    return out;
}

LogPayloadBmsStatus_t LogPayload_FromBmsStatus(const AMS_BMS_Data_t *p_bms)
{
    LogPayloadBmsStatus_t out = {0};
    if (p_bms == NULL) {
        return out;
    }
    out.ui32_fault_flags = p_bms->ui32_fault_flags;
    out.ui16_pec_errors  = p_bms->ui16_pec_errors;
    return out;
}

LogPayloadFileHeader_t LogPayload_FileHeader(uint8_t ui8_num_blocks)
{
    const LogPayloadFileHeader_t out = {
        .ui8_format_version = (uint8_t)LOG_FORMAT_VERSION,
        .ui8_num_blocks     = ui8_num_blocks,
        .ui16_block_size_B  = (uint16_t)LOG_BLOCK_SIZE_B,
        .ui8_fw_major       = (uint8_t)FW_VERSION_MAJOR,
        .ui8_fw_minor       = (uint8_t)FW_VERSION_MINOR,
        .ui8_fw_patch       = (uint8_t)FW_VERSION_PATCH,
        .ui8_build_flags    = (uint8_t)FW_BUILD_FLAGS,
    };
    return out;
}

LogPayloadPump_t LogPayload_FromPump(const AMS_Pump_Data_t *p_pump)
{
    LogPayloadPump_t out = {0};
    if (p_pump == NULL) {
        return out;
    }
    out.ui16_pump_duty_permille = p_pump->ui16_pump_duty_permille;
    out.ui8_mode                = (uint8_t)p_pump->e_mode;
    out.ui8_output_ok           = p_pump->b_output_ok ? 1U : 0U;
    return out;
}

LogPayloadHealth_t LogPayload_FromHealth(const AMS_Safety_Flags_t *p_flags, uint32_t ui32_broker_faults,
                                         uint32_t ui32_console_dropped_B, uint16_t ui16_link_dropped_frames,
                                         uint8_t ui8_status_flags)
{
    LogPayloadHealth_t out = {0};
    out.ui8_status_flags         = ui8_status_flags;
    out.ui32_broker_faults       = ui32_broker_faults;
    out.ui32_console_dropped_B   = ui32_console_dropped_B;
    out.ui16_link_dropped_frames = ui16_link_dropped_frames;
    if (p_flags != NULL) {
        uint8_t ui8_mask = 0U;
        ui8_mask |= p_flags->b_vehicle_data_fresh    ? LOG_FRESH_BIT_VEHICLE       : 0U;
        ui8_mask |= p_flags->b_adc_data_fresh        ? LOG_FRESH_BIT_ADC           : 0U;
        ui8_mask |= p_flags->b_gps_data_fresh        ? LOG_FRESH_BIT_GPS           : 0U;
        ui8_mask |= p_flags->b_bms_data_fresh        ? LOG_FRESH_BIT_BMS           : 0U;
        ui8_mask |= p_flags->b_telemetry_data_fresh  ? LOG_FRESH_BIT_TELEMETRY     : 0U;
        ui8_mask |= p_flags->b_powertrain_data_fresh ? LOG_FRESH_BIT_POWERTRAIN    : 0U;
        ui8_mask |= p_flags->b_battery_stats_fresh   ? LOG_FRESH_BIT_BATTERY_STATS : 0U;
        ui8_mask |= p_flags->b_pump_data_fresh       ? LOG_FRESH_BIT_PUMP          : 0U;
        out.ui8_fresh_mask = ui8_mask;
    }
    return out;
}
