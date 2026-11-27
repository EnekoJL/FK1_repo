/**
 * @file    test_AMS_sim_lap.c
 * @brief   Unit tests for Algorithms/AMS_sim_lap.c (bench session model).
 *          Real sensor and cell-stats code linked: the simulated values must
 *          go through the same conversions as the real ones.
 *          Adapted from AMS_GitHub (removed there in 5fc9c43) for Testing_FK1.
 */

#include <math.h>
#include <string.h>
#include "unity.h"
#include "Algorithms/AMS_sim_lap.h"
#include "AMS_BmsConfig.h"

TEST_SOURCE_FILE("Algorithms/AMS_sim_lap.c")
TEST_SOURCE_FILE("Algorithms/AMS_sensors.c")
TEST_SOURCE_FILE("Algorithms/AMS_cell_stats.c")

#define STEP_MS 10u

static SimLapState_t s_state;

void setUp(void) { vd_SimLap_Init(&s_state); }
void tearDown(void) {}

static void prv_run(uint32_t ui32_ms)
{
    for (uint32_t ui32_t = 0u; ui32_t < ui32_ms; ui32_t += STEP_MS) {
        vd_SimLap_Step(&s_state, STEP_MS);
    }
}

void test_Init_is_a_cold_bike_at_the_start(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, s_state.ui32_time_ms);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, s_state.f_lap_pos);
    TEST_ASSERT_EQUAL_FLOAT(SIM_SOC_START, s_state.f_soc);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, SIM_SPEED_MIN_KMH, s_state.f_speed_kmh);
    TEST_ASSERT_EQUAL_FLOAT(24.0f, s_state.f_pack_temp_C);
}

void test_Speed_and_acceleration_stay_plausible(void)
{
    float f_min = 1000.0f, f_max = 0.0f, f_min_accel = 0.0f, f_max_accel = 0.0f;
    for (uint32_t ui32_t = 0u; ui32_t < 300000u; ui32_t += STEP_MS) {
        vd_SimLap_Step(&s_state, STEP_MS);
        f_min = fminf(f_min, s_state.f_speed_kmh);
        f_max = fmaxf(f_max, s_state.f_speed_kmh);
        f_min_accel = fminf(f_min_accel, s_state.f_accel_ms2);
        f_max_accel = fmaxf(f_max_accel, s_state.f_accel_ms2);
    }
    TEST_ASSERT_TRUE(f_min >= SIM_SPEED_MIN_KMH - 0.1f);
    TEST_ASSERT_TRUE(f_max <= SIM_SPEED_MAX_KMH + 0.1f);
    TEST_ASSERT_TRUE(f_max > SIM_SPEED_MAX_KMH - 1.0f);
    TEST_ASSERT_TRUE(f_min_accel < -7.0f);    /* hard braking */
    TEST_ASSERT_TRUE(f_min_accel > -11.0f);   /* but not above ~1.1 g */
    TEST_ASSERT_TRUE(f_max_accel > 3.0f);
    TEST_ASSERT_TRUE(f_max_accel < 6.0f);
    TEST_ASSERT_TRUE(s_state.ui32_laps >= 3u);
}

void test_Lap_time_matches_length_and_mean_speed(void)
{
    uint32_t ui32_t = 0u;
    while ((s_state.ui32_laps == 0u) && (ui32_t < 400000u)) {
        vd_SimLap_Step(&s_state, STEP_MS);
        ui32_t += STEP_MS;
    }
    /* 2 km at roughly 90 km/h: ~80 s */
    TEST_ASSERT_UINT32_WITHIN(15000u, 80000u, ui32_t);
}

void test_Throttle_when_accelerating_regen_when_braking(void)
{
    bool b_saw_drive = false, b_saw_regen = false;
    for (uint32_t ui32_t = 0u; ui32_t < 60000u; ui32_t += STEP_MS) {
        vd_SimLap_Step(&s_state, STEP_MS);
        if (s_state.f_accel_ms2 > 1.0f) {
            TEST_ASSERT_TRUE(s_state.f_throttle > 0.0f);
            TEST_ASSERT_TRUE(s_state.f_torque_Nm > 0.0f);
            TEST_ASSERT_TRUE(s_state.f_pack_current_A > 0.0f);    /* discharging */
            b_saw_drive = true;
        }
        if (s_state.f_accel_ms2 < -5.0f) {
            TEST_ASSERT_EQUAL_FLOAT(0.0f, s_state.f_throttle);
            TEST_ASSERT_TRUE(s_state.f_torque_Nm < 0.0f);
            TEST_ASSERT_TRUE(s_state.f_pack_current_A < 0.0f);    /* regen charges */
            b_saw_regen = true;
        }
        TEST_ASSERT_TRUE(s_state.f_torque_Nm <= SIM_TORQUE_MAX_NM);
        TEST_ASSERT_TRUE(s_state.f_torque_Nm >= -SIM_REGEN_TORQUE_NM);
    }
    TEST_ASSERT_TRUE(b_saw_drive);
    TEST_ASSERT_TRUE(b_saw_regen);
}

void test_Soc_and_charge_drain_and_temperatures_rise(void)
{
    prv_run(600000u);   /* 10 min */
    TEST_ASSERT_TRUE(s_state.f_soc < SIM_SOC_START);
    TEST_ASSERT_TRUE(s_state.f_soc > 0.5f);
    TEST_ASSERT_TRUE(s_state.f_charge_As < 0.0f);              /* discharge counts down */
    TEST_ASSERT_TRUE(s_state.f_pack_temp_C > 24.1f);
    TEST_ASSERT_TRUE(s_state.f_motor_temp_C > 30.0f);
    TEST_ASSERT_TRUE(s_state.f_motor_temp_C < 85.0f);
    /* As counter and SOC say the same thing */
    const float f_used_As = (SIM_SOC_START - s_state.f_soc) * SIM_PACK_CAPACITY_AH * 3600.0f;
    TEST_ASSERT_FLOAT_WITHIN(1.0f, -f_used_As, s_state.f_charge_As);
}

void test_Gps_track_closes_and_is_near_the_circuit(void)
{
    GPS_Data_t start, gps;
    vd_SimLap_FillGps(&s_state, 1000u, &start);
    while (s_state.ui32_laps == 0u) {
        vd_SimLap_Step(&s_state, STEP_MS);
        vd_SimLap_FillGps(&s_state, 1000u, &gps);
        TEST_ASSERT_INT32_WITHIN(8000, SIM_TRACK_LAT_UDEG, gps.i32_latitude_udeg);    /* < 0.9 km */
        TEST_ASSERT_INT32_WITHIN(10000, SIM_TRACK_LON_UDEG, gps.i32_longitude_udeg);
        TEST_ASSERT_TRUE(gps.ui16_course_cdeg < 36000u);
    }
    vd_SimLap_FillGps(&s_state, 1000u, &gps);
    TEST_ASSERT_INT32_WITHIN(150, start.i32_latitude_udeg, gps.i32_latitude_udeg);    /* back within ~15 m */
    TEST_ASSERT_INT32_WITHIN(200, start.i32_longitude_udeg, gps.i32_longitude_udeg);
}

void test_Gps_fix_time_and_course_follow_the_motion(void)
{
    prv_run(1000u);
    GPS_Data_t gps1, gps2;
    vd_SimLap_FillGps(&s_state, 5000u, &gps1);
    TEST_ASSERT_TRUE(gps1.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT16(2026u, gps1.ui16_year);
    TEST_ASSERT_EQUAL_UINT8(1u, gps1.ui8_month);
    TEST_ASSERT_EQUAL_UINT8(1u, gps1.ui8_day);
    TEST_ASSERT_EQUAL_UINT8(10u, gps1.ui8_hour);
    TEST_ASSERT_EQUAL_UINT8(0u, gps1.ui8_minute);
    TEST_ASSERT_EQUAL_UINT8(1u, gps1.ui8_second);
    TEST_ASSERT_EQUAL_UINT32(5000u, gps1.ui32_last_fix_tick_ms);
    TEST_ASSERT_INT32_WITHIN(1, (int32_t)lroundf(s_state.f_speed_kmh * 1000.0f), gps1.i32_vel_kmh_x1000);

    /* Over 200 ms the position moves in the direction the course points to. */
    prv_run(200u);
    vd_SimLap_FillGps(&s_state, 5200u, &gps2);
    const float f_dn = (float)(gps2.i32_latitude_udeg - gps1.i32_latitude_udeg);
    const float f_de = (float)(gps2.i32_longitude_udeg - gps1.i32_longitude_udeg) * 0.7495f;
    float f_moved_deg = atan2f(f_de, f_dn) * 57.29578f;
    if (f_moved_deg < 0.0f) {
        f_moved_deg += 360.0f;
    }
    TEST_ASSERT_FLOAT_WITHIN(8.0f, (float)gps1.ui16_course_cdeg / 100.0f, f_moved_deg);
}

void test_Adc_fills_only_the_fk1_fields_through_the_real_sensor_code(void)
{
    AMS_ADC_Data_t adc;
    Vehicle_Data_t vehicle;
    (void)memset(&adc, 0, sizeof(adc));
    adc.i16_coolant_inlet_cC = -27315;   /* what the Broker holds: must survive */
    prv_run(5000u);
    vd_SimLap_FillAdc(&s_state, &adc, &vehicle);
    TEST_ASSERT_UINT32_WITHIN(400u, 13200u, vehicle.ui32_battery_12v_mV);
    TEST_ASSERT_UINT32_WITHIN(10u, 3300u, adc.ui32_vdda_actual_mV);
    TEST_ASSERT_INT32_WITHIN(400, 3800, adc.i32_mcu_temp_cC);
    TEST_ASSERT_EQUAL_INT16(-27315, adc.i16_coolant_inlet_cC);
    TEST_ASSERT_EQUAL_UINT32(0u, adc.ui32_voltage_adc2_ch1_mV);
}

void test_Bms_is_shaped_like_the_real_fk1_bms(void)
{
    AMS_BMS_Data_t bms;
    prv_run(30000u);
    vd_SimLap_FillBms(&s_state, &bms);
    uint32_t ui32_sum = 0u;
    for (uint32_t i = 0u; i < BMS_TOTAL_CELLS; i++) {
        TEST_ASSERT_TRUE(bms.ui16_cell_mV[i] > 3300u);
        TEST_ASSERT_TRUE(bms.ui16_cell_mV[i] < 4250u);
        ui32_sum += bms.ui16_cell_mV[i];
    }
    TEST_ASSERT_EQUAL_UINT32(ui32_sum, bms.ui32_pack_voltage_mV);
    TEST_ASSERT_EQUAL_UINT32(ui32_sum, ui32_SimLap_PackVoltage_mV(&s_state));
    TEST_ASSERT_TRUE(bms.cell_stats.ui16_max_mV - bms.cell_stats.ui16_min_mV <= 21u);
    for (uint32_t i = 0u; i < BMS_NTC_PACK_COUNT; i++) {
        TEST_ASSERT_INT16_WITHIN(300, 2400, bms.i16_pack_ntc_cC[i]);
    }
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, bms.i16_balance_ntc_cC);
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, bms.i16_critical_ntc_cC);
    TEST_ASSERT_EQUAL_INT32(0, bms.i32_pack_current_mA);       /* no producer on the real BMS either */
    TEST_ASSERT_EQUAL_UINT16(0u, bms.ui16_soc_percent_x10);
    TEST_ASSERT_EQUAL_HEX32(0u, bms.ui32_fault_flags);
}

void test_Powertrain_and_ivt_agree_with_the_session(void)
{
    /* Run until the bike is accelerating hard */
    do {
        vd_SimLap_Step(&s_state, STEP_MS);
    } while (s_state.f_accel_ms2 < 3.0f);
    AMS_Powertrain_Data_t pt;
    vd_SimLap_FillPowertrain(&s_state, &pt);
    TEST_ASSERT_INT32_WITHIN(1, (int32_t)lroundf(s_state.f_speed_kmh * SIM_RPM_PER_KMH), pt.i32_inverter_rpm);
    TEST_ASSERT_TRUE(pt.i32_actual_torque_mNm > 0);
    TEST_ASSERT_TRUE(pt.i16_throttle_percent_x10 > 0);
    TEST_ASSERT_TRUE(pt.i16_throttle_percent_x10 <= 1000);
    TEST_ASSERT_TRUE(pt.i32_motor_current_rms_mA > 0);
    TEST_ASSERT_TRUE(pt.i32_inverter_battery_current_mA > 0);
    TEST_ASSERT_UINT32_WITHIN(500u, ui32_SimLap_PackVoltage_mV(&s_state), pt.ui32_battery_voltage_mV);
    TEST_ASSERT_EQUAL_UINT8(0u, pt.ui8_tpdo_seen_mask);   /* set by the parser, not here */

    int32_t i32_current_mA;
    int16_t i16_temp_cC;
    int32_t i32_charge_As;
    vd_SimLap_FillIvt(&s_state, &i32_current_mA, &i16_temp_cC, &i32_charge_As);
    TEST_ASSERT_TRUE(i32_current_mA < 0);   /* discharge < 0, as the GUI demo */
    TEST_ASSERT_INT32_WITHIN(1000, -pt.i32_inverter_battery_current_mA * 100 / 98, i32_current_mA);
    TEST_ASSERT_TRUE(i32_charge_As <= 0);
}

void test_Deterministic_and_long_steps_are_capped(void)
{
    SimLapState_t a, b;
    vd_SimLap_Init(&a);
    vd_SimLap_Init(&b);
    for (int i = 0; i < 500; i++) {
        vd_SimLap_Step(&a, STEP_MS);
        vd_SimLap_Step(&b, STEP_MS);
    }
    TEST_ASSERT_EQUAL_MEMORY(&a, &b, sizeof(a));
    vd_SimLap_Step(&a, 60000u);   /* a debugger pause: one step of at most 1 s */
    TEST_ASSERT_EQUAL_UINT32(b.ui32_time_ms + 1000u, a.ui32_time_ms);
    vd_SimLap_Step(&a, 0u);       /* no time: no change */
    TEST_ASSERT_EQUAL_UINT32(b.ui32_time_ms + 1000u, a.ui32_time_ms);
}

void test_Null_guards(void)
{
    AMS_ADC_Data_t adc;
    Vehicle_Data_t vehicle;
    GPS_Data_t gps;
    AMS_BMS_Data_t bms;
    AMS_Powertrain_Data_t pt;
    int32_t i32_a;
    int16_t i16_b;
    vd_SimLap_Init(NULL);
    vd_SimLap_Step(NULL, 10u);
    vd_SimLap_FillAdc(NULL, &adc, &vehicle);
    vd_SimLap_FillAdc(&s_state, NULL, &vehicle);
    vd_SimLap_FillAdc(&s_state, &adc, NULL);
    vd_SimLap_FillGps(NULL, 0u, &gps);
    vd_SimLap_FillGps(&s_state, 0u, NULL);
    vd_SimLap_FillBms(NULL, &bms);
    vd_SimLap_FillBms(&s_state, NULL);
    vd_SimLap_FillPowertrain(NULL, &pt);
    vd_SimLap_FillPowertrain(&s_state, NULL);
    vd_SimLap_FillIvt(&s_state, NULL, &i16_b, &i32_a);
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_SimLap_PackVoltage_mV(NULL));
}
