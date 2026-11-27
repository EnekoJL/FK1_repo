/**
 * @file    test_AMS_log_payloads.c
 * @brief   Unit tests for Algorithms/AMS_log_payloads.c — pure, no mocks needed.
 */

#include "unity.h"
#include "Algorithms/AMS_log_payloads.h"
#include "AMS_Version.h"
#include <stdio.h>
#include <string.h>

TEST_SOURCE_FILE("Algorithms/AMS_log_payloads.c")

void setUp(void) {}
void tearDown(void) {}

void test_FromGps_copies_fields_and_folds_utc_to_ms_of_day(void)
{
    GPS_Data_t gps = {0};
    gps.b_fix_valid        = true;
    gps.i32_latitude_udeg  = 43123456;
    gps.i32_longitude_udeg = -2987654;
    gps.i32_vel_kmh_x1000  = 45500;
    gps.ui16_course_cdeg   = 27015;
    gps.ui8_hour = 10; gps.ui8_minute = 15; gps.ui8_second = 30; gps.ui16_millisecond = 200;
    gps.ui8_day = 30; gps.ui8_month = 9; gps.ui16_year = 2026;

    LogPayloadGps_t payload = LogPayload_FromGps(&gps);

    TEST_ASSERT_EQUAL_INT32(43123456, payload.i32_latitude_udeg);
    TEST_ASSERT_EQUAL_INT32(-2987654, payload.i32_longitude_udeg);
    TEST_ASSERT_EQUAL_INT32(45500, payload.i32_vel_kmh_x1000);
    TEST_ASSERT_EQUAL_UINT32(36930200U, payload.ui32_utc_time_of_day_ms);
    TEST_ASSERT_EQUAL_UINT16(27015U, payload.ui16_course_cdeg);
    TEST_ASSERT_EQUAL_UINT16(2026U, payload.ui16_year);
    TEST_ASSERT_EQUAL_UINT8(9U, payload.ui8_month);
    TEST_ASSERT_EQUAL_UINT8(30U, payload.ui8_day);
    TEST_ASSERT_EQUAL_UINT8(1U, payload.ui8_fix_valid);
}

void test_FromGps_last_ms_of_day_does_not_overflow(void)
{
    GPS_Data_t gps = {0};
    gps.ui8_hour = 23; gps.ui8_minute = 59; gps.ui8_second = 59; gps.ui16_millisecond = 999;

    TEST_ASSERT_EQUAL_UINT32(86399999U, LogPayload_FromGps(&gps).ui32_utc_time_of_day_ms);
}

void test_FromGps_no_fix_and_null_input(void)
{
    GPS_Data_t gps = {0};
    TEST_ASSERT_EQUAL_UINT8(0U, LogPayload_FromGps(&gps).ui8_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(0U, LogPayload_FromGps(NULL).ui32_utc_time_of_day_ms);
}

void test_FormatFilename__valid_gps_collision_zero_formats_datetime(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year   = 2026;
    gps.ui8_month   = 10;
    gps.ui8_day     = 10;
    gps.ui8_hour    = 15;
    gps.ui8_minute  = 42;
    gps.ui8_second  = 30;

    char s_out[32];
    bool b_ok = b_LogPayload_FormatFilename(&gps, 0U, s_out, (uint8_t)sizeof(s_out));

    TEST_ASSERT_TRUE(b_ok);
    TEST_ASSERT_EQUAL_STRING("20261010_154230.bin", s_out);
}

void test_FormatFilename__valid_gps_collision_nonzero_formats_suffix(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year   = 2026;
    gps.ui8_month   = 10;
    gps.ui8_day     = 10;
    gps.ui8_hour    = 15;
    gps.ui8_minute  = 42;
    gps.ui8_second  = 30;

    char s_out[32];
    bool b_ok_1 = b_LogPayload_FormatFilename(&gps, 1U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok_1);
    TEST_ASSERT_EQUAL_STRING("20261010_154230_1.bin", s_out);

    bool b_ok_2 = b_LogPayload_FormatFilename(&gps, 42U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok_2);
    TEST_ASSERT_EQUAL_STRING("20261010_154230_42.bin", s_out);
}

void test_FormatFilename__invalid_year_formats_session_fallback(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year = 2023; /* older than 2024 threshold */
    gps.ui8_month = 5;
    gps.ui8_day   = 12;

    char s_out[32];
    bool b_ok = b_LogPayload_FormatFilename(&gps, 0U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok);
    TEST_ASSERT_EQUAL_STRING("session_000.bin", s_out);

    b_ok = b_LogPayload_FormatFilename(&gps, 7U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok);
    TEST_ASSERT_EQUAL_STRING("session_007.bin", s_out);
}

void test_FormatFilename__null_gps_formats_session_fallback(void)
{
    char s_out[32];
    bool b_ok = b_LogPayload_FormatFilename(NULL, 12U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok);
    TEST_ASSERT_EQUAL_STRING("session_012.bin", s_out);
}

void test_FormatFilename__invalid_month_or_day_formats_session_fallback(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year = 2026;
    gps.ui8_month = 13; /* Invalid month */
    gps.ui8_day   = 1;

    char s_out[32];
    bool b_ok = b_LogPayload_FormatFilename(&gps, 3U, s_out, (uint8_t)sizeof(s_out));
    TEST_ASSERT_TRUE(b_ok);
    TEST_ASSERT_EQUAL_STRING("session_003.bin", s_out);
}

void test_FormatFilename__buffer_too_small_returns_false(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year  = 2026;
    gps.ui8_month  = 10;
    gps.ui8_day    = 10;
    gps.ui8_hour   = 15;
    gps.ui8_minute = 42;
    gps.ui8_second = 30;

    char s_small[10]; /* Need 20 bytes for 20261010_154230.bin */
    bool b_ok = b_LogPayload_FormatFilename(&gps, 0U, s_small, (uint8_t)sizeof(s_small));
    TEST_ASSERT_FALSE(b_ok);
    TEST_ASSERT_EQUAL_UINT8('\0', s_small[0]);
}

void test_FormatFilename__null_buffer_or_zero_length_returns_false(void)
{
    GPS_Data_t gps = {0};
    gps.ui16_year = 2026;

    TEST_ASSERT_FALSE(b_LogPayload_FormatFilename(&gps, 0U, NULL, 32U));

    char s_buf[32];
    TEST_ASSERT_FALSE(b_LogPayload_FormatFilename(&gps, 0U, s_buf, 0U));
}


/* =========================================================================
 * LogPayload_FromBms — BMS record v2
 * ========================================================================= */

void test_FromBms_copies_28_cells_and_the_ntcs_padding_unused_slots(void)
{
    AMS_BMS_Data_t bms = {0};
    for (unsigned i = 0; i < BMS_TOTAL_CELLS; i++)    { bms.ui16_cell_mV[i]    = (uint16_t)(3600u + i); }
    for (unsigned i = 0; i < BMS_NTC_PACK_COUNT; i++) { bms.i16_pack_ntc_cC[i] = (int16_t)(2500 + 10 * (int)i); }
    bms.i16_balance_ntc_cC   = 4100;
    bms.i16_critical_ntc_cC  = -500;
    bms.ui32_fault_flags     = BMS_FAULT_CELL_VOLTAGE;   /* not in the record */
    bms.ui16_pec_errors      = 42u;                      /* not in the record */
    bms.cell_stats.ui16_mean_mV = 27u;                   /* derived: not in the record */

    const LogPayloadBms_t log = LogPayload_FromBms(&bms);

    TEST_ASSERT_EQUAL_UINT16(3600u, log.aui16_cell_mV[0]);
    TEST_ASSERT_EQUAL_UINT16(3627u, log.aui16_cell_mV[BMS_TOTAL_CELLS - 1]);
    TEST_ASSERT_EQUAL_INT16(2500,   log.ai16_pack_ntc_cC[0]);
    TEST_ASSERT_EQUAL_INT16(2540,   log.ai16_pack_ntc_cC[BMS_NTC_PACK_COUNT - 1]);
    /* Testing_FK1: slots past the 5 real NTCs keep the AMS layout, as "no data" */
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, log.ai16_pack_ntc_cC[BMS_NTC_PACK_COUNT]);
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, log.ai16_pack_ntc_cC[LOG_BMS_PACK_NTC_SLOTS - 1]);
    TEST_ASSERT_EQUAL_INT16(4100,   log.i16_balance_ntc_cC);
    TEST_ASSERT_EQUAL_INT16(-500,   log.i16_critical_ntc_cC);
}

/* 28 x 2 B cells + 12 x 2 B NTC slots = 80 B, nothing else (same layout as AMS_GitHub) */
void test_FromBms_record_is_80_bytes_and_fits_a_log_record(void)
{
    TEST_ASSERT_EQUAL_UINT(80u, sizeof(LogPayloadBms_t));
    TEST_ASSERT_EQUAL_UINT(2u * BMS_TOTAL_CELLS + 2u * (LOG_BMS_PACK_NTC_SLOTS + 2u), sizeof(LogPayloadBms_t));
    TEST_ASSERT_TRUE(sizeof(LogPayloadBms_t) <= LOG_MAX_PAYLOAD_B);
    TEST_ASSERT_EQUAL_UINT(3u, LOG_FORMAT_VERSION);
}

void test_FromBms_null_input_is_all_zero(void)
{
    const LogPayloadBms_t log = LogPayload_FromBms(NULL);
    TEST_ASSERT_EQUAL_UINT16(0u, log.aui16_cell_mV[0]);
    TEST_ASSERT_EQUAL_INT16(0,   log.ai16_pack_ntc_cC[0]);
    TEST_ASSERT_EQUAL_INT16(0,   log.i16_critical_ntc_cC);
}

/* ---------------- Format v3 / LiveLink records ---------------- */

void test_Record_sizes_are_pinned(void)
{
    TEST_ASSERT_EQUAL_UINT(22u, sizeof(LogPayloadAdc_t));
    TEST_ASSERT_EQUAL_UINT(16u, sizeof(LogPayloadGpsStatus_t));
    TEST_ASSERT_EQUAL_UINT(4u,  sizeof(LogPayloadSuspension_t));
    TEST_ASSERT_EQUAL_UINT(6u,  sizeof(LogPayloadBmsStatus_t));
    TEST_ASSERT_EQUAL_UINT(4u,  sizeof(LogPayloadPump_t));
    TEST_ASSERT_EQUAL_UINT(12u, sizeof(LogPayloadHealth_t));
    TEST_ASSERT_EQUAL_UINT(8u,  sizeof(LogPayloadFileHeader_t));
}

void test_FileHeader_carries_format_block_size_and_firmware_version(void)
{
    const LogPayloadFileHeader_t header = LogPayload_FileHeader(6u);

    TEST_ASSERT_EQUAL_UINT8(LOG_FORMAT_VERSION, header.ui8_format_version);
    TEST_ASSERT_EQUAL_UINT8(6u, header.ui8_num_blocks);
    TEST_ASSERT_EQUAL_UINT16(LOG_BLOCK_SIZE_B, header.ui16_block_size_B);
    TEST_ASSERT_EQUAL_UINT8(FW_VERSION_MAJOR, header.ui8_fw_major);
    TEST_ASSERT_EQUAL_UINT8(FW_VERSION_MINOR, header.ui8_fw_minor);
    TEST_ASSERT_EQUAL_UINT8(FW_VERSION_PATCH, header.ui8_fw_patch);
    TEST_ASSERT_EQUAL_UINT8(FW_BUILD_FLAGS, header.ui8_build_flags);
}

void test_FileHeader_wire_bytes_are_little_endian_in_field_order(void)
{
    const LogPayloadFileHeader_t header = LogPayload_FileHeader(0u);
    uint8_t aui8_bytes[sizeof(header)];
    (void)memcpy(aui8_bytes, &header, sizeof(header));

    const uint8_t aui8_expected[8] = {(uint8_t)LOG_FORMAT_VERSION, 0u,
                                      (uint8_t)(LOG_BLOCK_SIZE_B & 0xFFu), (uint8_t)(LOG_BLOCK_SIZE_B >> 8),
                                      (uint8_t)FW_VERSION_MAJOR, (uint8_t)FW_VERSION_MINOR,
                                      (uint8_t)FW_VERSION_PATCH, (uint8_t)FW_BUILD_FLAGS};
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_expected, aui8_bytes, 8u);
}

void test_FW_version_string_matches_the_numbers(void)
{
    char s_expected[16];
    (void)snprintf(s_expected, sizeof(s_expected), "%u.%u.%u", (unsigned)FW_VERSION_MAJOR,
                   (unsigned)FW_VERSION_MINOR, (unsigned)FW_VERSION_PATCH);
    TEST_ASSERT_EQUAL_STRING(s_expected, FW_VERSION_STRING);
}

void test_FromAdc_copies_pin_and_derived_values(void)
{
    AMS_ADC_Data_t adc = {0};
    adc.ui32_voltage_adc1_mV     = 2950u;
    adc.ui32_voltage_adc2_ch1_mV = 1840u;
    adc.ui32_voltage_adc2_ch2_mV = 920u;
    adc.ui32_pump_pot_mV         = 1650u;
    adc.ui32_vdda_actual_mV      = 3308u;
    adc.i32_mcu_temp_cC          = 2813;
    adc.i16_coolant_inlet_cC     = 2512;
    adc.i16_coolant_outlet_cC    = -27315;   /* error sentinel passes through */
    Vehicle_Data_t vehicle = {.ui32_battery_12v_mV = 12500u, .ui32_susp_travel_1_dmm = 1452u,
                              .ui32_susp_travel_2_dmm = 485u};

    const LogPayloadAdc_t log = LogPayload_FromAdc(&adc, &vehicle);

    TEST_ASSERT_EQUAL_UINT16(2950u, log.ui16_batt_12v_pin_mV);
    TEST_ASSERT_EQUAL_UINT16(1840u, log.ui16_susp_1_pin_mV);
    TEST_ASSERT_EQUAL_UINT16(920u,  log.ui16_susp_2_pin_mV);
    TEST_ASSERT_EQUAL_UINT16(1650u, log.ui16_pump_pot_mV);
    TEST_ASSERT_EQUAL_UINT16(3308u, log.ui16_vdda_mV);
    TEST_ASSERT_EQUAL_INT16(2813,   log.i16_mcu_temp_cC);
    TEST_ASSERT_EQUAL_INT16(2512,   log.i16_coolant_inlet_cC);
    TEST_ASSERT_EQUAL_INT16(-27315, log.i16_coolant_outlet_cC);
    TEST_ASSERT_EQUAL_UINT16(12500u, log.ui16_battery_12v_mV);
    TEST_ASSERT_EQUAL_UINT16(1452u,  log.ui16_susp_travel_1_dmm);
    TEST_ASSERT_EQUAL_UINT16(485u,   log.ui16_susp_travel_2_dmm);
}

void test_FromAdc_saturates_out_of_range_values(void)
{
    AMS_ADC_Data_t adc = {0};
    adc.ui32_voltage_adc1_mV = 70000u;
    adc.ui32_vdda_actual_mV  = 65535u;   /* boundary stays */
    adc.i32_mcu_temp_cC      = 40000;
    Vehicle_Data_t vehicle = {.ui32_battery_12v_mV = 0xFFFFFFFFu};

    LogPayloadAdc_t log = LogPayload_FromAdc(&adc, &vehicle);
    TEST_ASSERT_EQUAL_UINT16(65535u, log.ui16_batt_12v_pin_mV);
    TEST_ASSERT_EQUAL_UINT16(65535u, log.ui16_vdda_mV);
    TEST_ASSERT_EQUAL_INT16(32767,   log.i16_mcu_temp_cC);
    TEST_ASSERT_EQUAL_UINT16(65535u, log.ui16_battery_12v_mV);

    adc.i32_mcu_temp_cC = -40000;
    log = LogPayload_FromAdc(&adc, NULL);
    TEST_ASSERT_EQUAL_INT16(-32768, log.i16_mcu_temp_cC);
}

void test_FromAdc_null_arguments_leave_their_fields_zero(void)
{
    const Vehicle_Data_t vehicle = {.ui32_battery_12v_mV = 12000u};
    LogPayloadAdc_t log = LogPayload_FromAdc(NULL, &vehicle);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_vdda_mV);
    TEST_ASSERT_EQUAL_UINT16(12000u, log.ui16_battery_12v_mV);

    AMS_ADC_Data_t adc = {0};
    adc.ui32_vdda_actual_mV = 3300u;
    log = LogPayload_FromAdc(&adc, NULL);
    TEST_ASSERT_EQUAL_UINT16(3300u, log.ui16_vdda_mV);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_battery_12v_mV);
}

void test_FromGpsStatus_copies_counters_and_null_is_zero(void)
{
    GPS_Data_t gps = {0};
    gps.ui32_lost_fix_count     = 3u;
    gps.ui32_current_no_fix_ms  = 2100u;
    gps.ui32_no_fix_duration_ms = 9000u;
    gps.ui32_last_fix_tick_ms   = 123456u;

    LogPayloadGpsStatus_t log = LogPayload_FromGpsStatus(&gps);
    TEST_ASSERT_EQUAL_UINT32(3u,      log.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(2100u,   log.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(9000u,   log.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(123456u, log.ui32_last_fix_tick_ms);

    log = LogPayload_FromGpsStatus(NULL);
    TEST_ASSERT_EQUAL_UINT32(0u, log.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(0u, log.ui32_last_fix_tick_ms);
}

void test_FromBmsStatus_copies_faults_and_null_is_zero(void)
{
    AMS_BMS_Data_t bms = {0};
    bms.ui32_fault_flags = 0x80000005u;
    bms.ui16_pec_errors  = 17u;

    LogPayloadBmsStatus_t log = LogPayload_FromBmsStatus(&bms);
    TEST_ASSERT_EQUAL_HEX32(0x80000005u, log.ui32_fault_flags);
    TEST_ASSERT_EQUAL_UINT16(17u, log.ui16_pec_errors);

    log = LogPayload_FromBmsStatus(NULL);
    TEST_ASSERT_EQUAL_HEX32(0u, log.ui32_fault_flags);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_pec_errors);
}

void test_FromPump_copies_command_and_null_is_zero(void)
{
    const AMS_Pump_Data_t pump = {.ui16_pump_duty_permille = 500u, .e_mode = PUMP_MODE_MANUAL_STEP,
                                  .b_output_ok = true};
    LogPayloadPump_t log = LogPayload_FromPump(&pump);
    TEST_ASSERT_EQUAL_UINT16(500u, log.ui16_pump_duty_permille);
    TEST_ASSERT_EQUAL_UINT8(1u, log.ui8_mode);
    TEST_ASSERT_EQUAL_UINT8(1u, log.ui8_output_ok);

    /* Same bytes as the LiveLink golden frame 1 payload (F4 01 01 01). */
    const uint8_t aui8_expected[4] = {0xF4u, 0x01u, 0x01u, 0x01u};
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_expected, (const uint8_t *)&log, 4u);

    log = LogPayload_FromPump(NULL);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_pump_duty_permille);
    TEST_ASSERT_EQUAL_UINT8(0u, log.ui8_output_ok);
}

void test_FromHealth_builds_fresh_mask_bit_per_domain(void)
{
    AMS_Safety_Flags_t flags = {0};
    LogPayloadHealth_t log = LogPayload_FromHealth(&flags, 4u, 120u, 7u, 0x01u);
    TEST_ASSERT_EQUAL_HEX8(0x01u, log.ui8_status_flags);
    TEST_ASSERT_EQUAL_HEX8(0x00u, log.ui8_fresh_mask);
    TEST_ASSERT_EQUAL_UINT32(4u,   log.ui32_broker_faults);
    TEST_ASSERT_EQUAL_UINT32(120u, log.ui32_console_dropped_B);
    TEST_ASSERT_EQUAL_UINT16(7u,   log.ui16_link_dropped_frames);

    flags.b_adc_data_fresh  = true;
    flags.b_pump_data_fresh = true;
    log = LogPayload_FromHealth(&flags, 0u, 0u, 0u, 0u);
    TEST_ASSERT_EQUAL_HEX8(LOG_FRESH_BIT_ADC | LOG_FRESH_BIT_PUMP, log.ui8_fresh_mask);

    flags = (AMS_Safety_Flags_t){true, true, true, true, true, true, true, true};
    log = LogPayload_FromHealth(&flags, 0u, 0u, 0u, 0u);
    TEST_ASSERT_EQUAL_HEX8(0xFFu, log.ui8_fresh_mask);
}

void test_FromHealth_null_flags_gives_empty_mask(void)
{
    const LogPayloadHealth_t log = LogPayload_FromHealth(NULL, 1u, 2u, 3u, 0u);
    TEST_ASSERT_EQUAL_HEX8(0x00u, log.ui8_status_flags);
    TEST_ASSERT_EQUAL_HEX8(0x00u, log.ui8_fresh_mask);
    TEST_ASSERT_EQUAL_UINT32(1u, log.ui32_broker_faults);
    TEST_ASSERT_EQUAL_UINT32(2u, log.ui32_console_dropped_B);
    TEST_ASSERT_EQUAL_UINT16(3u, log.ui16_link_dropped_frames);
}

void test_FromSuspension_copies_and_saturates(void)
{
    Vehicle_Data_t vehicle = {.ui32_battery_12v_mV = 12500u, .ui32_susp_travel_1_dmm = 1452u,
                              .ui32_susp_travel_2_dmm = 485u};
    LogPayloadSuspension_t log = LogPayload_FromSuspension(&vehicle);
    TEST_ASSERT_EQUAL_UINT16(1452u, log.ui16_susp_travel_1_dmm);
    TEST_ASSERT_EQUAL_UINT16(485u,  log.ui16_susp_travel_2_dmm);

    vehicle.ui32_susp_travel_1_dmm = 70000u;
    log = LogPayload_FromSuspension(&vehicle);
    TEST_ASSERT_EQUAL_UINT16(65535u, log.ui16_susp_travel_1_dmm);

    log = LogPayload_FromSuspension(NULL);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_susp_travel_1_dmm);
    TEST_ASSERT_EQUAL_UINT16(0u, log.ui16_susp_travel_2_dmm);
}

void test_FromCan_copies_the_frame_raw(void)
{
    const uint8_t aui8_data[8] = { 0xDEU, 0xADU, 0xBEU, 0xEFU, 1U, 2U, 3U, 4U };
    const LogPayloadCan_t p = LogPayload_FromCan(0x481U, aui8_data, 8U);
    TEST_ASSERT_EQUAL_HEX16(0x481U, p.ui16_can_id);
    TEST_ASSERT_EQUAL_UINT8(8U, p.ui8_dlc);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_data, p.aui8_data, 8U);
}

void test_FromCan_short_dlc_zero_fills_and_long_dlc_is_clamped(void)
{
    const uint8_t aui8_data[8] = { 9U, 8U, 7U, 6U, 5U, 4U, 3U, 2U };
    LogPayloadCan_t p = LogPayload_FromCan(0x521U, aui8_data, 6U);
    TEST_ASSERT_EQUAL_UINT8(6U, p.ui8_dlc);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_data, p.aui8_data, 6U);
    TEST_ASSERT_EQUAL_HEX8(0U, p.aui8_data[6]);
    TEST_ASSERT_EQUAL_HEX8(0U, p.aui8_data[7]);

    p = LogPayload_FromCan(0x1FFFF181U, aui8_data, 15U);   /* only 11 ID bits, DLC <= 8 */
    TEST_ASSERT_EQUAL_HEX16(0x181U, p.ui16_can_id);
    TEST_ASSERT_EQUAL_UINT8(8U, p.ui8_dlc);
}

void test_FromCan_null_data_gives_dlc_0(void)
{
    const LogPayloadCan_t p = LogPayload_FromCan(0x181U, NULL, 8U);
    TEST_ASSERT_EQUAL_HEX16(0x181U, p.ui16_can_id);
    TEST_ASSERT_EQUAL_UINT8(0U, p.ui8_dlc);
}
