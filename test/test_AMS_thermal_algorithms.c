/**
 * @file    test_AMS_thermal_algorithms.c
 * @brief   Unit tests for Algorithms/AMS_thermal_algorithms.c — pure, no
 *          mocks needed (no hardware/RTOS dependency).
 */

#include "unity.h"
#include "Algorithms/AMS_thermal_algorithms.h"

TEST_SOURCE_FILE("Algorithms/AMS_thermal_algorithms.c")

void setUp(void) {}
void tearDown(void) {}

/* =========================================================================
 * Basic spatial stats: max/min/avg/delta and which cell each belongs to,
 * from a single reading.
 * ========================================================================= */

void test_Fold_computes_spatial_stats_from_one_reading(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    int16_t cells[4] = { 2500, 3100, 2800, 2200 }; /* centi-C: 25.00, 31.00, 28.00, 22.00 */
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, cells, 4, &out));

    TEST_ASSERT_EQUAL_INT16(3100, out.i16_max_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(2200, out.i16_min_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(2650, out.i16_avg_cell_temp_cC); /* (2500+3100+2800+2200)/4 */
    TEST_ASSERT_EQUAL_INT16(900,  out.i16_delta_temp_cC);    /* 3100-2200 */
    TEST_ASSERT_EQUAL_UINT8(1, out.ui8_hottest_cell_id);
    TEST_ASSERT_EQUAL_UINT8(3, out.ui8_coldest_cell_id);
}

/* =========================================================================
 * Session worst-case must persist across readings — a milder second
 * reading must not overwrite the session max temp/delta seen earlier.
 * ========================================================================= */

void test_Fold_session_max_persists_across_milder_readings(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    AMS_ThermalStats_t out = {0};

    int16_t hot[2]  = { 4500, 3000 }; /* delta 1500, max 4500 */
    int16_t mild[2] = { 2600, 2500 }; /* delta 100,  max 2600 */

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, hot, 2, &out));
    TEST_ASSERT_EQUAL_INT16(4500, out.i16_session_max_temp_cC);
    TEST_ASSERT_EQUAL_INT16(1500, out.i16_session_max_delta_cC);

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, mild, 2, &out));
    /* This-sample fields reflect the milder reading... */
    TEST_ASSERT_EQUAL_INT16(2600, out.i16_max_cell_temp_cC);
    /* ...but session worst-case must still remember the earlier hot reading */
    TEST_ASSERT_EQUAL_INT16(4500, out.i16_session_max_temp_cC);
    TEST_ASSERT_EQUAL_INT16(1500, out.i16_session_max_delta_cC);
}

/* Session max delta and session max temp are tracked independently: a
 * cooler pack with a bigger spread raises only the delta */
void test_Fold_session_delta_grows_while_max_temp_stays(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    AMS_ThermalStats_t out = {0};

    int16_t hot_even[2]   = { 4000, 3900 }; /* max 4000, delta 100  */
    int16_t cool_spread[2] = { 3500, 2000 }; /* max 3500, delta 1500 */

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, hot_even, 2, &out));
    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, cool_spread, 2, &out));

    TEST_ASSERT_EQUAL_INT16(4000, out.i16_session_max_temp_cC);
    TEST_ASSERT_EQUAL_INT16(1500, out.i16_session_max_delta_cC);
}

/* =========================================================================
 * Session average is a TIME-average of the spatial mean, not the spatial
 * mean itself — two readings with different spatial means must blend.
 * ========================================================================= */

void test_Fold_session_avg_is_time_average_of_spatial_mean(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    AMS_ThermalStats_t out = {0};

    int16_t reading_a[1] = { 2000 }; /* spatial mean 2000 */
    int16_t reading_b[1] = { 4000 }; /* spatial mean 4000 */

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, reading_a, 1, &out));
    TEST_ASSERT_EQUAL_INT16(2000, out.i16_session_avg_temp_cC);

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, reading_b, 1, &out));
    TEST_ASSERT_EQUAL_INT16(3000, out.i16_session_avg_temp_cC); /* (2000+4000)/2 samples */
}

/* =========================================================================
 * Negative temperatures (cold morning, or an NTC error sentinel landing in
 * the array) — the flat-index math and delta/avg folds must not assume
 * positive-only centi-C values.
 * ========================================================================= */

void test_Fold_all_negative_temperatures(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    int16_t cells[3] = { -500, -1500, -800 }; /* -5.00, -15.00, -8.00 C */
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, cells, 3, &out));

    TEST_ASSERT_EQUAL_INT16(-500,  out.i16_max_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(-1500, out.i16_min_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(-933,  out.i16_avg_cell_temp_cC); /* (-500-1500-800)/3, truncated */
    TEST_ASSERT_EQUAL_INT16(1000,  out.i16_delta_temp_cC);    /* -500 - (-1500) */
    TEST_ASSERT_EQUAL_UINT8(0, out.ui8_hottest_cell_id);
    TEST_ASSERT_EQUAL_UINT8(1, out.ui8_coldest_cell_id);
}

void test_Fold_mixed_sign_temperatures(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    int16_t cells[3] = { -200, 0, 300 }; /* -2.00, 0.00, 3.00 C */
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, cells, 3, &out));

    TEST_ASSERT_EQUAL_INT16(300,  out.i16_max_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(-200, out.i16_min_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(500,  out.i16_delta_temp_cC); /* 300 - (-200) */
}

/* =========================================================================
 * NTC error sentinel filtering — a disconnected/shorted channel must not
 * pollute min/max/avg/delta or be picked as "coldest cell."
 * ========================================================================= */

void test_Fold_skips_sentinel_channels_from_all_stats(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    /* cell 1 is a dead/disconnected NTC channel */
    int16_t cells[3] = { 2500, BMS_NTC_ERROR_SENTINEL_cC, 2700 };
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_TRUE(b_ThermalCalc_Fold(&acc, cells, 3, &out));

    TEST_ASSERT_EQUAL_INT16(2700, out.i16_max_cell_temp_cC);
    TEST_ASSERT_EQUAL_INT16(2500, out.i16_min_cell_temp_cC); /* NOT the sentinel */
    TEST_ASSERT_EQUAL_INT16(2600, out.i16_avg_cell_temp_cC); /* (2500+2700)/2 valid channels, not /3 */
    TEST_ASSERT_EQUAL_INT16(200,  out.i16_delta_temp_cC);
    TEST_ASSERT_EQUAL_UINT8(2, out.ui8_hottest_cell_id);
    TEST_ASSERT_EQUAL_UINT8(0, out.ui8_coldest_cell_id); /* not the dead channel at id 1 */
}

void test_Fold_all_sentinel_channels_returns_false_and_does_not_touch_state(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    int16_t cells[2] = { BMS_NTC_ERROR_SENTINEL_cC, BMS_NTC_ERROR_SENTINEL_cC };
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_FALSE(b_ThermalCalc_Fold(&acc, cells, 2, &out));
    TEST_ASSERT_FALSE(acc.b_primed); /* accumulator untouched, same as a NULL/zero-count call */
}

/* =========================================================================
 * NULL / zero-count safety.
 * ========================================================================= */

void test_Fold_null_or_zero_count_returns_false_and_do_not_crash(void)
{
    AMS_ThermalAccumulator_t acc = {0};
    int16_t cells[1] = { 2500 };
    AMS_ThermalStats_t out = {0};

    TEST_ASSERT_FALSE(b_ThermalCalc_Fold(NULL, cells, 1, &out));
    TEST_ASSERT_FALSE(b_ThermalCalc_Fold(&acc, NULL, 1, &out));
    TEST_ASSERT_FALSE(b_ThermalCalc_Fold(&acc, cells, 0, &out));
    TEST_ASSERT_FALSE(b_ThermalCalc_Fold(&acc, cells, 1, NULL));
}
