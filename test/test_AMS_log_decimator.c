/**
 * @file    test_AMS_log_decimator.c
 * @brief   Unit tests for Algorithms/AMS_log_decimator.c and the AMS_LogConfig.h
 *          dividers — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_log_decimator.h"
#include "AMS_LogConfig.h"

TEST_SOURCE_FILE("Algorithms/AMS_log_decimator.c")

void setUp(void) {}
void tearDown(void) {}

/** Counts how many of n_samples ticks are kept. */
static uint32_t prv_kept(LogDecimator_t *p_decim, uint32_t ui32_samples)
{
    uint32_t ui32_kept = 0U;
    for (uint32_t i = 0U; i < ui32_samples; i++) {
        if (b_LogDecim_Tick(p_decim)) {
            ui32_kept++;
        }
    }
    return ui32_kept;
}

void test_divider_1_keeps_every_sample(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 1U);
    TEST_ASSERT_EQUAL_UINT32(50U, prv_kept(&decim, 50U));
}

void test_divider_0_keeps_nothing(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 0U);
    TEST_ASSERT_EQUAL_UINT32(0U, prv_kept(&decim, 50U));
}

void test_divider_n_keeps_first_then_every_nth(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 4U);
    const bool ab_expected[9] = {true, false, false, false, true, false, false, false, true};
    for (uint32_t i = 0U; i < 9U; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(ab_expected[i], b_LogDecim_Tick(&decim), "sample index");
    }
}

void test_divider_100_keeps_one_per_100(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 100U);
    TEST_ASSERT_EQUAL_UINT32(10U, prv_kept(&decim, 1000U));
}

void test_init_restarts_the_count(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 3U);
    TEST_ASSERT_TRUE(b_LogDecim_Tick(&decim));
    TEST_ASSERT_FALSE(b_LogDecim_Tick(&decim));
    vd_LogDecim_Init(&decim, 3U);
    TEST_ASSERT_TRUE(b_LogDecim_Tick(&decim));
}

void test_null_is_safe(void)
{
    vd_LogDecim_Init(NULL, 3U);
    TEST_ASSERT_FALSE(b_LogDecim_Tick(NULL));
}

void test_max_divider_does_not_overflow(void)
{
    LogDecimator_t decim;
    vd_LogDecim_Init(&decim, 65535U);
    TEST_ASSERT_TRUE(b_LogDecim_Tick(&decim));
    TEST_ASSERT_EQUAL_UINT32(0U, prv_kept(&decim, 65534U));
    TEST_ASSERT_TRUE(b_LogDecim_Tick(&decim));
}

/* ---- AMS_LogConfig.h: the default rates give the expected dividers ---- */

void test_config_producer_rates_follow_the_hardware(void)
{
    TEST_ASSERT_EQUAL_UINT32(4U,   LOG_PRODUCER_ADC_HZ);
    TEST_ASSERT_EQUAL_UINT32(100U, LOG_PRODUCER_SUSPENSION_HZ);
    TEST_ASSERT_EQUAL_UINT32(10U,  LOG_PRODUCER_BMS_HZ);   /* BMS task at 100 ms since 2026-11-28 */
    TEST_ASSERT_EQUAL_UINT32(100U, LOG_PRODUCER_PUMP_HZ);
}

void test_config_default_dividers(void)
{
    TEST_ASSERT_EQUAL_UINT32(1U,   LOG_DIVIDER_ADC);
    TEST_ASSERT_EQUAL_UINT32(1U,   LOG_DIVIDER_SUSPENSION);
    TEST_ASSERT_EQUAL_UINT32(1U,   LOG_DIVIDER_BMS);
    TEST_ASSERT_EQUAL_UINT32(100U, LOG_DIVIDER_PUMP);
    TEST_ASSERT_EQUAL_UINT32(1U,   LOG_DIVIDER_GPS);
}

void test_config_rate_rule(void)
{
    TEST_ASSERT_TRUE(LOG_RATE_IS_VALID(100u, 0u));
    TEST_ASSERT_TRUE(LOG_RATE_IS_VALID(100u, 25u));
    TEST_ASSERT_FALSE(LOG_RATE_IS_VALID(100u, 30u));
    TEST_ASSERT_FALSE(LOG_RATE_IS_VALID(4u, 8u));
    TEST_ASSERT_EQUAL_UINT32(0U, LOG_DIVIDER(100u, 0u));
    TEST_ASSERT_EQUAL_UINT32(4U, LOG_DIVIDER(100u, 25u));
}
