/**
 * @file    test_AMS_recovery.c
 * @brief   Unit tests for Algorithms/AMS_recovery.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_recovery.h"

TEST_SOURCE_FILE("Algorithms/AMS_recovery.c")

static AMS_HoldDetector_t s_det;

void setUp(void) {}
void tearDown(void) {}

/* Feeds the boot check every 10 ms with the button held, from t0 to t_end
 * inclusive; returns the first non-WAIT result (WAIT if none). */
static AMS_RecoveryBoot_t prv_boot_held(uint32_t ui32_t0, uint32_t ui32_t_end)
{
    for (uint32_t t = ui32_t0; t <= ui32_t_end; t += RECOVERY_SAMPLE_PERIOD_MS) {
        AMS_RecoveryBoot_t e = e_Recovery_BootStep(&s_det, true, t);
        if (e != RECOVERY_BOOT_WAIT) {
            return e;
        }
    }
    return RECOVERY_BOOT_WAIT;
}

/* =========================================================================
 * Boot decision
 * ========================================================================= */

void test_Boot_not_pressed_is_normal_on_first_sample(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_NORMAL, e_Recovery_BootStep(&s_det, false, 0u));
}

/* H = RECOVERY_HOLD_MS (3 s): the tests below are written against it */
#define H  RECOVERY_HOLD_MS

void test_Boot_held_for_hold_time_enters_recovery(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, prv_boot_held(0u, H - 10u));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_ENTER, e_Recovery_BootStep(&s_det, true, H));
}

void test_Boot_hold_time_is_3s(void)
{
    TEST_ASSERT_EQUAL_UINT32(3000u, RECOVERY_HOLD_MS);
}

void test_Boot_released_10ms_before_hold_time_is_normal(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, prv_boot_held(0u, H - 20u));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_NORMAL, e_Recovery_BootStep(&s_det, false, H - 10u));
}

/* A bounce mid-way ends the check: the boot goes normal, no second chance */
void test_Boot_bounce_mid_way_is_normal(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, prv_boot_held(0u, 500u));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_NORMAL, e_Recovery_BootStep(&s_det, false, 510u));
}

/* Hold time is measured from the first sample, not from tick 0 */
void test_Boot_hold_time_starts_at_first_sample(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, prv_boot_held(250u, 250u + H - 10u));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_ENTER, e_Recovery_BootStep(&s_det, true, 250u + H));
}

void test_Boot_tick_wrap_around_still_counts_hold_time(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    const uint32_t t0 = 0xFFFFFF00u;   /* wraps ~256 ms later */
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, e_Recovery_BootStep(&s_det, true, t0));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_WAIT, e_Recovery_BootStep(&s_det, true, t0 + H - 1u));
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_ENTER, e_Recovery_BootStep(&s_det, true, t0 + H));
}

void test_Boot_null_detector_is_normal(void)
{
    TEST_ASSERT_EQUAL(RECOVERY_BOOT_NORMAL, e_Recovery_BootStep(NULL, true, 0u));
}

/* =========================================================================
 * Exit decision (inside recovery)
 * ========================================================================= */

/* Still holding the boot press: must not exit (would reset-loop) */
void test_Exit_ignores_press_still_held_from_boot(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, true);
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 0u));
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 3u * H));
}

void test_Exit_new_press_held_hold_time_fires_once(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, true);
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 0u));     /* boot press */
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, false, 100u));  /* released: armed */
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 2000u));  /* new press */
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 2000u + H - 1u));
    TEST_ASSERT_TRUE(b_HoldDetector_Update(&s_det, true, 2000u + H));
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 2000u + 2u * H));  /* once per press */
}

void test_Exit_short_press_does_not_fire_and_restarts(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, true);
    (void)b_HoldDetector_Update(&s_det, false, 0u);
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 100u));
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, false, H));     /* H - 100 ms, too short */
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, H + 100u)); /* starts again */
    TEST_ASSERT_FALSE(b_HoldDetector_Update(&s_det, true, 2u * H));
    TEST_ASSERT_TRUE(b_HoldDetector_Update(&s_det, true, 2u * H + 100u));
}

void test_Exit_fires_again_after_release_and_new_hold(void)
{
    vd_HoldDetector_Init(&s_det, RECOVERY_HOLD_MS, false);
    (void)b_HoldDetector_Update(&s_det, true, 0u);
    TEST_ASSERT_TRUE(b_HoldDetector_Update(&s_det, true, H));
    (void)b_HoldDetector_Update(&s_det, false, H + 100u);
    (void)b_HoldDetector_Update(&s_det, true, H + 200u);
    TEST_ASSERT_TRUE(b_HoldDetector_Update(&s_det, true, 2u * H + 200u));
}

void test_Detector_null_is_safe(void)
{
    vd_HoldDetector_Init(NULL, RECOVERY_HOLD_MS, true);
    TEST_ASSERT_FALSE(b_HoldDetector_Update(NULL, true, 0u));
}

/* =========================================================================
 * Status LEDs
 * ========================================================================= */

void test_Leds_blue_blinks_with_500ms_half_period(void)
{
    TEST_ASSERT_TRUE(RecoveryLeds_FromStatus(false, false, false, 0u).b_blue);
    TEST_ASSERT_TRUE(RecoveryLeds_FromStatus(false, false, false, 499u).b_blue);
    TEST_ASSERT_FALSE(RecoveryLeds_FromStatus(false, false, false, 500u).b_blue);
    TEST_ASSERT_TRUE(RecoveryLeds_FromStatus(false, false, false, 1000u).b_blue);
}

void test_Leds_follow_usb_activity_and_error(void)
{
    AMS_RecoveryLeds_t leds = RecoveryLeds_FromStatus(true, false, false, 0u);
    TEST_ASSERT_TRUE(leds.b_green);
    TEST_ASSERT_FALSE(leds.b_orange);
    TEST_ASSERT_FALSE(leds.b_red);

    leds = RecoveryLeds_FromStatus(false, true, true, 0u);
    TEST_ASSERT_FALSE(leds.b_green);
    TEST_ASSERT_TRUE(leds.b_orange);
    TEST_ASSERT_TRUE(leds.b_red);
}
