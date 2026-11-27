/**
 * @file    test_AMS_sensors.c
 * @brief   Unit tests for the Algorithms/AMS_sensors.c domain logic.
 *
 *          Pure functions, no hardware/RTOS dependency: runs on the host
 *          (gcc) with no mocks. Run with: ./executeTests.sh test_AMS_sensors
 *
 *          The factory calibration values used here (vrefint_cal 1500,
 *          ts_cal1 650, ts_cal2 950) are made up: only the formulas are
 *          checked. Real values come from the MCU's ROM.
 */

#include "unity.h"
#include "Algorithms/AMS_sensors.h"
#include "AMS_DataTypes.h"

TEST_SOURCE_FILE("Algorithms/AMS_sensors.c")

void setUp(void) {}
void tearDown(void) {}

/* =========================================================================
 * ui32_Sensors_CalcVddaMv — actual ADC reference from VREFINT
 * ========================================================================= */

/* Live VREFINT == factory count: board runs exactly at the calibration
 * voltage, so VDDA comes back as VREFINT_CAL_MV (3300 mV). */
void test_CalcVddaMv_equals_nominal_when_vrefint_equals_calibration(void)
{
    TEST_ASSERT_EQUAL_UINT32(VREFINT_CAL_MV, ui32_Sensors_CalcVddaMv(1500, 1500));
}

/* Half the count -> double the supply (VREFINT is fixed, the reference moved). */
void test_CalcVddaMv_scales_inversely_with_vrefint_reading(void)
{
    TEST_ASSERT_EQUAL_UINT32(VREFINT_CAL_MV * 2u, ui32_Sensors_CalcVddaMv(750, 1500));
}

/* A realistic low supply: 3.0 V reads VREFINT 10% higher than at 3.3 V. */
void test_CalcVddaMv_low_supply_reads_below_nominal(void)
{
    TEST_ASSERT_EQUAL_UINT32(3000u, ui32_Sensors_CalcVddaMv(1650, 1500));
}

/* Channel not populated yet: no division by zero, nominal instead. */
void test_CalcVddaMv_zero_vrefint_falls_back_to_nominal(void)
{
    TEST_ASSERT_EQUAL_UINT32(VREFINT_CAL_MV, ui32_Sensors_CalcVddaMv(0, 1500));
}

/* =========================================================================
 * ui32_Sensors_CountsToMv — raw counts -> mV at the pin
 * ========================================================================= */

void test_CountsToMv_full_scale_is_the_reference(void)
{
    TEST_ASSERT_EQUAL_UINT32(3300u, ui32_Sensors_CountsToMv(ADC_MAX_COUNT, 3300u));
}

void test_CountsToMv_zero_counts_is_zero(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_Sensors_CountsToMv(0u, 3300u));
}

/* Mid-scale, truncated: 2048 * 3300 / 4095 = 1650.4 -> 1650. */
void test_CountsToMv_mid_scale_truncates(void)
{
    TEST_ASSERT_EQUAL_UINT32(1650u, ui32_Sensors_CountsToMv(2048u, 3300u));
}

/* Same count, lower reference -> lower voltage (supply compensation). */
void test_CountsToMv_follows_the_reference(void)
{
    TEST_ASSERT_EQUAL_UINT32(3000u, ui32_Sensors_CountsToMv(ADC_MAX_COUNT, 3000u));
}

/* =========================================================================
 * i32_Sensors_CalcMcuTempCc — internal sensor -> centi-°C
 * ========================================================================= */

/* At nominal VDDA the scaling is a no-op: a count equal to TS_CAL1 is 30.00 °C. */
void test_CalcMcuTempCc_at_cal1_point_is_30C(void)
{
    TEST_ASSERT_EQUAL_INT32((int32_t)TS_CAL1_TEMP_C * 100,
                            i32_Sensors_CalcMcuTempCc(650, VREFINT_CAL_MV, 650, 950));
}

void test_CalcMcuTempCc_at_cal2_point_is_110C(void)
{
    TEST_ASSERT_EQUAL_INT32((int32_t)TS_CAL2_TEMP_C * 100,
                            i32_Sensors_CalcMcuTempCc(950, VREFINT_CAL_MV, 650, 950));
}

/* Halfway between the two counts is halfway between 30 and 110 °C. */
void test_CalcMcuTempCc_midpoint_interpolates_to_70C(void)
{
    TEST_ASSERT_EQUAL_INT32(7000, i32_Sensors_CalcMcuTempCc(800, VREFINT_CAL_MV, 650, 950));
}

/* Below TS_CAL1 extrapolates below 30 °C (no clamping): 20 counts under
 * cal1 with 300 counts per 80 °C -> 30 - 5.33 = 24.67 °C. */
void test_CalcMcuTempCc_below_cal1_extrapolates(void)
{
    TEST_ASSERT_EQUAL_INT32(2467, i32_Sensors_CalcMcuTempCc(630, VREFINT_CAL_MV, 650, 950));
}

/* Supply compensation: at VDDA = 3000 mV, a raw 590 is 649 at 3.3 V
 * (590 * 3300 / 3000 = 649), i.e. just under the cal1 point. */
void test_CalcMcuTempCc_rescales_the_reading_to_3V3(void)
{
    /* (649 - 650) * 8000 / 300 + 3000 = 3000 - 26 = 2974 (integer division) */
    TEST_ASSERT_EQUAL_INT32(2974, i32_Sensors_CalcMcuTempCc(590, 3000u, 650, 950));
}

/* VDDA 0 (caller passed no reference): reading used as is, no division by zero. */
void test_CalcMcuTempCc_zero_vdda_uses_raw_reading(void)
{
    TEST_ASSERT_EQUAL_INT32((int32_t)TS_CAL1_TEMP_C * 100,
                            i32_Sensors_CalcMcuTempCc(650, 0u, 650, 950));
}

/* Blank/corrupt ROM calibration (cal2 <= cal1): flat 30 °C, never garbage. */
void test_CalcMcuTempCc_invalid_calibration_falls_back_to_30C(void)
{
    TEST_ASSERT_EQUAL_INT32((int32_t)TS_CAL1_TEMP_C * 100,
                            i32_Sensors_CalcMcuTempCc(800, VREFINT_CAL_MV, 900, 800));
    TEST_ASSERT_EQUAL_INT32((int32_t)TS_CAL1_TEMP_C * 100,
                            i32_Sensors_CalcMcuTempCc(800, VREFINT_CAL_MV, 900, 900));
}

/* =========================================================================
 * vd_Sensors_CalcVehicleSignals — pin mV -> vehicle signals
 * ========================================================================= */

/* 12V battery divider: (10k + 2.7k) / 2.7k = 127/27. 2700 mV at the pin
 * reads back as 12700 mV at the battery. */
void test_CalcVehicleSignals_battery_divider_scales_correctly(void)
{
    AMS_ADC_Data_t adc = {0};
    Vehicle_Data_t veh = {0};
    adc.ui32_voltage_adc1_mV = 2700;

    vd_Sensors_CalcVehicleSignals(&adc, &veh);

    TEST_ASSERT_EQUAL_UINT32((2700u * 127u) / 27u, veh.ui32_battery_12v_mV);
}

/* AiM ECLIPSE through the 3k6 / 10k divider: pin mV for a given sensor output */
static uint32_t prv_pin_mV(uint32_t ui32_sensor_mV)
{
    return (ui32_sensor_mV * POT_DIVIDER_DEN) / POT_DIVIDER_NUM;
}

static uint32_t prv_front_travel_dmm(uint32_t ui32_sensor_mV)
{
    AMS_ADC_Data_t adc = {0};
    Vehicle_Data_t veh = {0};
    adc.ui32_voltage_adc2_ch1_mV = prv_pin_mV(ui32_sensor_mV);
    vd_Sensors_CalcVehicleSignals(&adc, &veh);
    return veh.ui32_susp_travel_1_dmm;
}

/* 500 mV = fully extended = 0 mm (the old 0-5 V formula read 15 mm here) */
void test_Suspension_500mV_is_zero_travel(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, prv_front_travel_dmm(POT_SIGNAL_ZERO_MV));
}

/* 4500 mV = fully compressed = 150 mm (the old formula read ~138 mm) */
void test_Suspension_4500mV_is_full_travel(void)
{
    TEST_ASSERT_UINT32_WITHIN(1u, POT_SUSP_1_RANGE_MM * 10u, prv_front_travel_dmm(POT_SIGNAL_FULL_MV));
}

void test_Suspension_2500mV_is_half_travel(void)
{
    TEST_ASSERT_UINT32_WITHIN(1u, 750u, prv_front_travel_dmm(2500u));
}

/* 3k6 / 10k divider: 4.5 V at the sensor is 3.31 V at the pin */
void test_Suspension_divider_is_3k6_over_10k(void)
{
    TEST_ASSERT_UINT32_WITHIN(1u, 3309u, prv_pin_mV(4500u));
}

/* Below 500 mV (e.g. open wire < 100 mV) and above 4500 mV are clamped */
void test_Suspension_out_of_band_is_clamped(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, prv_front_travel_dmm(50u));
    TEST_ASSERT_EQUAL_UINT32(POT_SUSP_1_RANGE_MM * 10u, prv_front_travel_dmm(4800u));
}

/* Rear sensor: same signal, its own 50 mm range */
void test_Suspension_rear_uses_its_own_range(void)
{
    AMS_ADC_Data_t adc = {0};
    Vehicle_Data_t veh = {0};
    adc.ui32_voltage_adc2_ch2_mV = prv_pin_mV(POT_SIGNAL_FULL_MV);

    vd_Sensors_CalcVehicleSignals(&adc, &veh);

    TEST_ASSERT_UINT32_WITHIN(1u, POT_SUSP_2_RANGE_MM * 10u, veh.ui32_susp_travel_2_dmm);
}

void test_CalcVehicleSignals_zero_input_reads_zero(void)
{
    AMS_ADC_Data_t adc = {0};
    Vehicle_Data_t veh = { .ui32_battery_12v_mV = 1, .ui32_susp_travel_1_dmm = 1, .ui32_susp_travel_2_dmm = 1 };

    vd_Sensors_CalcVehicleSignals(&adc, &veh);

    TEST_ASSERT_EQUAL_UINT32(0u, veh.ui32_battery_12v_mV);
    TEST_ASSERT_EQUAL_UINT32(0u, veh.ui32_susp_travel_1_dmm);
    TEST_ASSERT_EQUAL_UINT32(0u, veh.ui32_susp_travel_2_dmm);
}

/* NULL-safety: must not crash on either NULL pointer. */
void test_CalcVehicleSignals_null_pointers_do_not_crash(void)
{
    AMS_ADC_Data_t adc = {0};
    Vehicle_Data_t veh = {0};

    vd_Sensors_CalcVehicleSignals(NULL, &veh);
    vd_Sensors_CalcVehicleSignals(&adc, NULL);
    TEST_PASS();
}
