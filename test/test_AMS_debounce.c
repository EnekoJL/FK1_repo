/**
 * @file    test_AMS_debounce.c
 * @brief   Unit tests for Algorithms/AMS_debounce.c — pure, no mocks needed.
 */

#include "unity.h"
#include "Algorithms/AMS_debounce.h"

TEST_SOURCE_FILE("Algorithms/AMS_debounce.c")

#define WINDOW_MS  30U

static AMS_DebounceState_t s_state;

void setUp(void)
{
    vd_Debounce_Init(&s_state, false, 1000U);
}

void tearDown(void) {}

void test_Init_accepts_boot_level_without_edge(void)
{
    AMS_DebounceState_t held = {0};
    vd_Debounce_Init(&held, true, 0U);   /* button held at power-up */

    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&held, true, 100U, WINDOW_MS));
    TEST_ASSERT_TRUE(held.b_stable_active);
}

void test_Bounce_shorter_than_window_gives_no_edge(void)
{
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&s_state, true,  1000U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&s_state, false, 1005U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&s_state, true,  1010U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&s_state, false, 1015U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(&s_state, false, 1100U, WINDOW_MS));
    TEST_ASSERT_FALSE(s_state.b_stable_active);
}

void test_Level_held_for_window_gives_exactly_one_activation(void)
{
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 1000U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 1029U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_ACTIVATED, e_Debounce_Update(&s_state, true, 1030U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 1040U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 5000U, WINDOW_MS));
}

void test_Bounce_restarts_the_window(void)
{
    (void)e_Debounce_Update(&s_state, true,  1000U, WINDOW_MS);
    (void)e_Debounce_Update(&s_state, false, 1020U, WINDOW_MS);  /* bounce */
    (void)e_Debounce_Update(&s_state, true,  1025U, WINDOW_MS);  /* window restarts here */

    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 1050U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_ACTIVATED, e_Debounce_Update(&s_state, true, 1055U, WINDOW_MS));
}

void test_Release_gives_deactivation(void)
{
    (void)e_Debounce_Update(&s_state, true, 1000U, WINDOW_MS);
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_ACTIVATED,   e_Debounce_Update(&s_state, true,  1030U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,        e_Debounce_Update(&s_state, false, 1100U, WINDOW_MS));
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_DEACTIVATED, e_Debounce_Update(&s_state, false, 1130U, WINDOW_MS));
    TEST_ASSERT_FALSE(s_state.b_stable_active);
}

void test_Timer_wraparound_is_handled(void)
{
    vd_Debounce_Init(&s_state, false, 0xFFFFFFF0U);
    (void)e_Debounce_Update(&s_state, true, 0xFFFFFFF0U, WINDOW_MS);

    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE,      e_Debounce_Update(&s_state, true, 0x0000000CU, WINDOW_MS)); /* 28 ms */
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_ACTIVATED, e_Debounce_Update(&s_state, true, 0x0000000EU, WINDOW_MS)); /* 30 ms */
}

void test_Zero_window_reports_immediately(void)
{
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_ACTIVATED, e_Debounce_Update(&s_state, true, 1000U, 0U));
}

void test_Null_state_is_safe(void)
{
    vd_Debounce_Init(NULL, true, 0U);
    TEST_ASSERT_EQUAL(DEBOUNCE_EDGE_NONE, e_Debounce_Update(NULL, true, 0U, WINDOW_MS));
}
