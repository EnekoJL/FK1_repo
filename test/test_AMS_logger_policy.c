/**
 * @file    test_AMS_logger_policy.c
 * @brief   Unit tests for Algorithms/AMS_logger_policy.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_logger_policy.h"

TEST_SOURCE_FILE("Algorithms/AMS_logger_policy.c")

#define LATENCY_MS 2000u
#define PERIOD_MS  1000u
#define EVERY_N    4u

void setUp(void) {}
void tearDown(void) {}

/* --- start / stop --- */

void test_RecordAction_all_four_combinations(void)
{
    TEST_ASSERT_EQUAL(LOGGER_ACTION_NONE,  e_LogPolicy_RecordAction(false, false));
    TEST_ASSERT_EQUAL(LOGGER_ACTION_START, e_LogPolicy_RecordAction(true,  false));
    TEST_ASSERT_EQUAL(LOGGER_ACTION_STOP,  e_LogPolicy_RecordAction(false, true));
    TEST_ASSERT_EQUAL(LOGGER_ACTION_NONE,  e_LogPolicy_RecordAction(true,  true));
}

/* --- latency seal --- */

void test_LatencySeal_not_due_before_the_limit(void)
{
    TEST_ASSERT_FALSE(b_LogPolicy_LatencySealDue(1000u, 1000u, LATENCY_MS));
    TEST_ASSERT_FALSE(b_LogPolicy_LatencySealDue(2999u, 1000u, LATENCY_MS));
}

void test_LatencySeal_due_at_and_after_the_limit(void)
{
    TEST_ASSERT_TRUE(b_LogPolicy_LatencySealDue(3000u, 1000u, LATENCY_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_LatencySealDue(9000u, 1000u, LATENCY_MS));
}

void test_LatencySeal_survives_tick_wrap(void)
{
    const uint32_t ui32_last_ms = 0xFFFFFF00u;
    TEST_ASSERT_FALSE(b_LogPolicy_LatencySealDue(ui32_last_ms + 1999u, ui32_last_ms, LATENCY_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_LatencySealDue(ui32_last_ms + LATENCY_MS, ui32_last_ms, LATENCY_MS));
}

void test_LatencySeal_zero_limit_is_always_due(void)
{
    TEST_ASSERT_TRUE(b_LogPolicy_LatencySealDue(5u, 5u, 0u));
}

/* --- f_sync --- */

void test_Sync_never_with_nothing_unsynced(void)
{
    TEST_ASSERT_FALSE(b_LogPolicy_SyncDue(0u, EVERY_N, 100000u, 0u, PERIOD_MS));
    TEST_ASSERT_FALSE(b_LogPolicy_SyncDue(0u, 0u, 0u, 0u, 0u));
}

void test_Sync_due_after_N_blocks_even_before_the_period(void)
{
    TEST_ASSERT_FALSE(b_LogPolicy_SyncDue(EVERY_N - 1u, EVERY_N, 1100u, 1000u, PERIOD_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_SyncDue(EVERY_N, EVERY_N, 1100u, 1000u, PERIOD_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_SyncDue(EVERY_N + 1u, EVERY_N, 1100u, 1000u, PERIOD_MS));
}

void test_Sync_due_after_the_period_with_one_block(void)
{
    TEST_ASSERT_FALSE(b_LogPolicy_SyncDue(1u, EVERY_N, 1999u, 1000u, PERIOD_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_SyncDue(1u, EVERY_N, 2000u, 1000u, PERIOD_MS));
}

void test_Sync_period_survives_tick_wrap(void)
{
    const uint32_t ui32_last_ms = 0xFFFFFE00u;
    TEST_ASSERT_FALSE(b_LogPolicy_SyncDue(1u, EVERY_N, ui32_last_ms + 999u, ui32_last_ms, PERIOD_MS));
    TEST_ASSERT_TRUE(b_LogPolicy_SyncDue(1u, EVERY_N, ui32_last_ms + PERIOD_MS, ui32_last_ms, PERIOD_MS));
}

/* --- running maximum --- */

void test_MaxMs_keeps_the_larger_value(void)
{
    TEST_ASSERT_EQUAL_UINT16(50u, ui16_LogPolicy_MaxMs(50u, 10u));
    TEST_ASSERT_EQUAL_UINT16(50u, ui16_LogPolicy_MaxMs(50u, 50u));
    TEST_ASSERT_EQUAL_UINT16(51u, ui16_LogPolicy_MaxMs(50u, 51u));
    TEST_ASSERT_EQUAL_UINT16(0u,  ui16_LogPolicy_MaxMs(0u, 0u));
}

void test_MaxMs_saturates_at_uint16_max(void)
{
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, ui16_LogPolicy_MaxMs(10u, 65535u));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, ui16_LogPolicy_MaxMs(10u, 65536u));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, ui16_LogPolicy_MaxMs(UINT16_MAX, 0xFFFFFFFFu));
}
