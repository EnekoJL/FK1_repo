/**
 * @file    test_AMS_button_press.c
 * @brief   Unit tests for Algorithms/AMS_button_press.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_button_press.h"

TEST_SOURCE_FILE("Algorithms/AMS_button_press.c")

#define LONG_MS BUTTON_LONG_PRESS_MS

static AMS_ButtonPress_t s_btn;

void setUp(void) { vd_ButtonPress_Init(&s_btn, false); }
void tearDown(void) {}

static AMS_ButtonEvent_t prv_feed(bool b_active, uint32_t ui32_now_ms)
{
    return e_ButtonPress_Update(&s_btn, b_active, ui32_now_ms, LONG_MS);
}

void test_Idle_reports_nothing(void)
{
    for (uint32_t t = 0; t < 5000u; t += 10u) {
        TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(false, t));
    }
}

void test_Short_press_is_reported_on_release(void)
{
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE,  prv_feed(true,  100u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE,  prv_feed(true,  300u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_SHORT, prv_feed(false, 400u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE,  prv_feed(false, 410u));
}

void test_Release_at_999_ms_is_short(void)
{
    (void)prv_feed(true, 0u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE,  prv_feed(true, LONG_MS - 1u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_SHORT, prv_feed(false, LONG_MS - 1u));
}

void test_Long_press_fires_at_1000_ms_without_waiting_for_release(void)
{
    (void)prv_feed(true, 0u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(true, LONG_MS - 1u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_LONG, prv_feed(true, LONG_MS));
}

void test_Long_press_fires_once_and_release_reports_nothing(void)
{
    (void)prv_feed(true, 0u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_LONG, prv_feed(true, 1200u));
    for (uint32_t t = 1210u; t < 10000u; t += 10u) {
        TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(true, t));
    }
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(false, 10000u));
}

void test_Presses_after_a_long_press_work_again(void)
{
    (void)prv_feed(true, 0u);
    (void)prv_feed(true, 1500u);
    (void)prv_feed(false, 1600u);
    (void)prv_feed(true, 2000u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_SHORT, prv_feed(false, 2100u));
    (void)prv_feed(true, 3000u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_LONG, prv_feed(true, 4000u));
}

/* Held at init (e.g. after the power-on recovery check): ignored until released */
void test_Button_held_at_init_is_ignored_until_released(void)
{
    vd_ButtonPress_Init(&s_btn, true);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(true,  0u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(true,  5000u));   /* no LONG */
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(false, 5010u));   /* no SHORT */
    (void)prv_feed(true, 6000u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_SHORT, prv_feed(false, 6100u));
}

void test_Tick_wrap_around_is_handled(void)
{
    const uint32_t ui32_start = 0xFFFFFF00u;   /* 256 ms before the wrap */
    (void)prv_feed(true, ui32_start);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, prv_feed(true, ui32_start + 500u));          /* wrapped, 500 ms */
    TEST_ASSERT_EQUAL(BUTTON_EVENT_LONG, prv_feed(true, ui32_start + LONG_MS));
}

void test_Short_press_across_the_wrap(void)
{
    (void)prv_feed(true, 0xFFFFFFF0u);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_SHORT, prv_feed(false, 0x00000050u));   /* 96 ms */
}

void test_Zero_long_time_reports_long_at_once(void)
{
    TEST_ASSERT_EQUAL(BUTTON_EVENT_LONG, e_ButtonPress_Update(&s_btn, true, 0u, 0u));
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, e_ButtonPress_Update(&s_btn, false, 10u, 0u));
}

void test_Null_state_is_safe(void)
{
    vd_ButtonPress_Init(NULL, true);
    TEST_ASSERT_EQUAL(BUTTON_EVENT_NONE, e_ButtonPress_Update(NULL, true, 0u, LONG_MS));
}
