/**
 * @file    test_AMS_cell_stats.c
 * @brief   Unit tests for Algorithms/AMS_cell_stats.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_cell_stats.h"

TEST_SOURCE_FILE("Algorithms/AMS_cell_stats.c")

static uint16_t s_cells[BMS_TOTAL_CELLS];
static AMS_CellVoltageStats_t s_out;

void setUp(void)
{
    for (unsigned i = 0; i < BMS_TOTAL_CELLS; i++) {
        s_cells[i] = 3700u;
    }
    s_out = (AMS_CellVoltageStats_t){0};
}

void tearDown(void) {}

void test_Equal_cells_min_max_mean_are_the_same(void)
{
    vd_CellStats_Compute(s_cells, BMS_TOTAL_CELLS, &s_out);

    TEST_ASSERT_EQUAL_UINT16(3700, s_out.ui16_min_mV);
    TEST_ASSERT_EQUAL_UINT16(3700, s_out.ui16_max_mV);
    TEST_ASSERT_EQUAL_UINT16(3700, s_out.ui16_mean_mV);
    TEST_ASSERT_EQUAL_UINT8(0,     s_out.ui8_min_cell_id);   /* first on ties */
    TEST_ASSERT_EQUAL_UINT8(0,     s_out.ui8_max_cell_id);
}

void test_Lowest_and_highest_cell_value_and_id(void)
{
    s_cells[5]  = 3600u;
    s_cells[20] = 3750u;

    vd_CellStats_Compute(s_cells, BMS_TOTAL_CELLS, &s_out);

    TEST_ASSERT_EQUAL_UINT16(3600, s_out.ui16_min_mV);
    TEST_ASSERT_EQUAL_UINT8(5,     s_out.ui8_min_cell_id);
    TEST_ASSERT_EQUAL_UINT16(3750, s_out.ui16_max_mV);
    TEST_ASSERT_EQUAL_UINT8(20,    s_out.ui8_max_cell_id);
}

/* (3600 + 3700 + 3800 + 3901) / 4 = 3750.25 -> 3750; +2 mV more -> 3750.75 -> 3751 */
void test_Mean_is_rounded(void)
{
    uint16_t cells[4] = { 3600u, 3700u, 3800u, 3901u };
    vd_CellStats_Compute(cells, 4u, &s_out);
    TEST_ASSERT_EQUAL_UINT16(3750, s_out.ui16_mean_mV);

    cells[3] = 3903u;
    vd_CellStats_Compute(cells, 4u, &s_out);
    TEST_ASSERT_EQUAL_UINT16(3751, s_out.ui16_mean_mV);
}

/* 28 x 65535 mV: the sum must not overflow */
void test_Extreme_values_do_not_overflow(void)
{
    for (unsigned i = 0; i < BMS_TOTAL_CELLS; i++) { s_cells[i] = 65535u; }
    s_cells[0] = 0u;

    vd_CellStats_Compute(s_cells, BMS_TOTAL_CELLS, &s_out);

    TEST_ASSERT_EQUAL_UINT16(0,     s_out.ui16_min_mV);
    TEST_ASSERT_EQUAL_UINT16(65535, s_out.ui16_max_mV);
    TEST_ASSERT_EQUAL_UINT16(63194, s_out.ui16_mean_mV);   /* 27*65535/28 = 63194.46 */
}

void test_Null_array_or_zero_count_gives_all_zero(void)
{
    s_out.ui16_max_mV = 1u;
    vd_CellStats_Compute(NULL, BMS_TOTAL_CELLS, &s_out);
    TEST_ASSERT_EQUAL_UINT16(0, s_out.ui16_max_mV);

    s_out.ui16_max_mV = 1u;
    vd_CellStats_Compute(s_cells, 0u, &s_out);
    TEST_ASSERT_EQUAL_UINT16(0, s_out.ui16_max_mV);

    vd_CellStats_Compute(s_cells, BMS_TOTAL_CELLS, NULL);   /* must not crash */
}
