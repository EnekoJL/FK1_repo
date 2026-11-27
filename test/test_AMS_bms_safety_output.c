/**
 * @file    test_AMS_bms_safety_output.c
 * @brief   Unit tests for Algorithms/AMS_bms_safety_output.c — the BMS_OK
 *          (PG10) / CHARGE_OK (PG11) decision (Testing_FK1).
 *
 *          Ported behaviour of ProgramaAlcaniz_2025 safety_BMS() (2.7 / 4.3 V,
 *          60 C, 8 s / 20 s, not latched), made fail-safe: LOW at boot until a
 *          fully good sample, failed reads count as voltage faults, an NTC in
 *          error counts as a temperature fault.
 */

#include "unity.h"
#include "AMS_BmsConfig.h"
#include "AMS_DataStructs.h"
#include "Algorithms/AMS_bms_safety_output.h"

TEST_SOURCE_FILE("Algorithms/AMS_bms_safety_output.c")

#define PERIOD_MS  250u   /* BMS_TASK_PERIOD_MS */

static AMS_BmsSafetyOutput_t s_state;
static uint32_t s_ui32_now_ms;

static const AMS_BmsSafetySample_t GOOD      = { .b_read_ok = true,  .b_voltage_fault = false, .b_temp_fault = false };
static const AMS_BmsSafetySample_t V_FAULT   = { .b_read_ok = true,  .b_voltage_fault = true,  .b_temp_fault = false };
static const AMS_BmsSafetySample_t T_FAULT   = { .b_read_ok = true,  .b_voltage_fault = false, .b_temp_fault = true  };
static const AMS_BmsSafetySample_t READ_FAIL = { .b_read_ok = false, .b_voltage_fault = false, .b_temp_fault = false };

void setUp(void)
{
    vd_BmsSafetyOut_Init(&s_state);
    s_ui32_now_ms = 1000u;
}

void tearDown(void) {}

/** One BMS cycle: advance time, feed the sample, return the output. */
static bool prv_step(const AMS_BmsSafetySample_t *p_sample)
{
    const bool b_ok = b_BmsSafetyOut_Update(&s_state, p_sample, s_ui32_now_ms,
                                            BMS_SAFETY_VOLTAGE_TRIP_MS, BMS_SAFETY_TEMP_TRIP_MS);
    s_ui32_now_ms += PERIOD_MS;
    return b_ok;
}

/** Feeds the same sample for ui32_ms; returns the last output. */
static bool prv_run(const AMS_BmsSafetySample_t *p_sample, uint32_t ui32_ms)
{
    bool b_ok = false;
    for (uint32_t t = 0u; t < ui32_ms; t += PERIOD_MS) {
        b_ok = prv_step(p_sample);
    }
    return b_ok;
}

/* ---------------------------- boot ------------------------------------- */

void test_Output_is_LOW_after_init(void)
{
    TEST_ASSERT_FALSE(s_state.b_output_ok);
}

void test_First_good_sample_closes_the_loop(void)
{
    TEST_ASSERT_TRUE(prv_step(&GOOD));
}

void test_Stays_LOW_at_boot_while_reads_fail(void)
{
    TEST_ASSERT_FALSE(prv_run(&READ_FAIL, 3000u));
}

void test_Stays_LOW_at_boot_with_a_fault_present(void)
{
    /* 2025 went HIGH at boot: a pack already out of range must never close the loop */
    TEST_ASSERT_FALSE(prv_run(&V_FAULT, 2000u));
    TEST_ASSERT_FALSE(prv_run(&T_FAULT, 2000u));
}

/* ---------------------------- voltage ---------------------------------- */

void test_Voltage_fault_shorter_than_8s_keeps_HIGH(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_TRUE(prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS - PERIOD_MS));
}

void test_Voltage_fault_for_8s_opens(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_FALSE(prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS + PERIOD_MS));
}

void test_Failed_reads_count_as_voltage_fault(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_TRUE(prv_run(&READ_FAIL, BMS_SAFETY_VOLTAGE_TRIP_MS - PERIOD_MS));
    TEST_ASSERT_FALSE(prv_run(&READ_FAIL, 2u * PERIOD_MS));
}

void test_Not_latched_one_good_sample_closes_again(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_FALSE(prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS + PERIOD_MS));
    TEST_ASSERT_TRUE(prv_step(&GOOD));
}

void test_A_good_sample_restarts_the_voltage_timer(void)
{
    prv_step(&GOOD);
    prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS - PERIOD_MS);
    prv_step(&GOOD);
    TEST_ASSERT_TRUE(prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS - PERIOD_MS));
}

/* ---------------------------- temperature ------------------------------ */

void test_Temperature_fault_for_8s_keeps_HIGH(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_TRUE(prv_run(&T_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS + PERIOD_MS));
}

void test_Temperature_fault_for_20s_opens(void)
{
    prv_step(&GOOD);
    TEST_ASSERT_FALSE(prv_run(&T_FAULT, BMS_SAFETY_TEMP_TRIP_MS + PERIOD_MS));
}

void test_Failed_read_keeps_the_temperature_run(void)
{
    prv_step(&GOOD);
    prv_run(&T_FAULT, BMS_SAFETY_TEMP_TRIP_MS - 2u * PERIOD_MS);
    /* a read failure in between neither resets nor stops the temperature run */
    prv_step(&READ_FAIL);
    TEST_ASSERT_FALSE(prv_run(&T_FAULT, 2u * PERIOD_MS));
}

void test_Timer_is_wraparound_safe(void)
{
    s_ui32_now_ms = 0xFFFFFFFFu - 1000u;
    prv_step(&GOOD);
    TEST_ASSERT_TRUE(prv_run(&V_FAULT, BMS_SAFETY_VOLTAGE_TRIP_MS - PERIOD_MS));
    TEST_ASSERT_FALSE(prv_run(&V_FAULT, 2u * PERIOD_MS));
}

void test_Null_arguments_give_LOW(void)
{
    TEST_ASSERT_FALSE(b_BmsSafetyOut_Update(NULL, &GOOD, 0u, 1u, 1u));
    TEST_ASSERT_FALSE(b_BmsSafetyOut_Update(&s_state, NULL, 0u, 1u, 1u));
    vd_BmsSafetyOut_Init(NULL);   /* no crash */
}

/* ---------------------------- fault checks ----------------------------- */

void test_Voltage_check_uses_the_2025_strict_limits(void)
{
    uint16_t aui16_cells[3] = {3700u, 3700u, 3700u};
    TEST_ASSERT_FALSE(b_BmsSafetyOut_IsVoltageFault(aui16_cells, 3u, BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV));

    aui16_cells[1] = BMS_SAFETY_CELL_UV_mV;          /* exactly 2.700 V: still OK (2025: < 2.7) */
    TEST_ASSERT_FALSE(b_BmsSafetyOut_IsVoltageFault(aui16_cells, 3u, BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV));
    aui16_cells[1] = BMS_SAFETY_CELL_UV_mV - 1u;
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsVoltageFault(aui16_cells, 3u, BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV));

    aui16_cells[1] = 3700u;
    aui16_cells[2] = BMS_SAFETY_CELL_OV_mV;          /* exactly 4.300 V: still OK (2025: > 4.3) */
    TEST_ASSERT_FALSE(b_BmsSafetyOut_IsVoltageFault(aui16_cells, 3u, BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV));
    aui16_cells[2] = BMS_SAFETY_CELL_OV_mV + 1u;
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsVoltageFault(aui16_cells, 3u, BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV));
}

void test_Voltage_check_null_or_empty_is_a_fault(void)
{
    const uint16_t ui16_cell = 3700u;
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsVoltageFault(NULL, 1u, 2700u, 4300u));
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsVoltageFault(&ui16_cell, 0u, 2700u, 4300u));
}

void test_Temperature_check_over_60C_or_open_NTC(void)
{
    int16_t ai16_ntc[BMS_NTC_PACK_COUNT] = {3000, 3100, 3200, 3300, 3400};
    TEST_ASSERT_FALSE(b_BmsSafetyOut_IsTempFault(ai16_ntc, BMS_NTC_PACK_COUNT, BMS_SAFETY_CELL_OT_cC, BMS_NTC_ERROR_SENTINEL_cC));

    ai16_ntc[2] = BMS_SAFETY_CELL_OT_cC;             /* exactly 60.00 C: still OK (2025: > 60) */
    TEST_ASSERT_FALSE(b_BmsSafetyOut_IsTempFault(ai16_ntc, BMS_NTC_PACK_COUNT, BMS_SAFETY_CELL_OT_cC, BMS_NTC_ERROR_SENTINEL_cC));
    ai16_ntc[2] = BMS_SAFETY_CELL_OT_cC + 1;
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsTempFault(ai16_ntc, BMS_NTC_PACK_COUNT, BMS_SAFETY_CELL_OT_cC, BMS_NTC_ERROR_SENTINEL_cC));

    ai16_ntc[2] = 3200;
    ai16_ntc[4] = BMS_NTC_ERROR_SENTINEL_cC;         /* open / shorted NTC */
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsTempFault(ai16_ntc, BMS_NTC_PACK_COUNT, BMS_SAFETY_CELL_OT_cC, BMS_NTC_ERROR_SENTINEL_cC));
}

void test_Temperature_check_null_or_empty_is_a_fault(void)
{
    const int16_t i16_ntc = 3000;
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsTempFault(NULL, 1u, 6000, BMS_NTC_ERROR_SENTINEL_cC));
    TEST_ASSERT_TRUE(b_BmsSafetyOut_IsTempFault(&i16_ntc, 0u, 6000, BMS_NTC_ERROR_SENTINEL_cC));
}
