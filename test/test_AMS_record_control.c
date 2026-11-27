/**
 * @file    test_AMS_record_control.c
 * @brief   Unit tests for Algorithms/AMS_record_control.c — pure, no mocks.
 */

#include "unity.h"
#include "Algorithms/AMS_record_control.h"

TEST_SOURCE_FILE("Algorithms/AMS_record_control.c")

static AMS_RecordCtrl_t s_ctrl;

void setUp(void)
{
    vd_RecordCtrl_Init(&s_ctrl);
}

void tearDown(void) {}

void test_Not_recording_at_boot(void)
{
    TEST_ASSERT_FALSE(b_RecordCtrl_Update(&s_ctrl, false));
    TEST_ASSERT_FALSE(b_RecordCtrl_IsArmed(&s_ctrl));
}

void test_Each_press_toggles_recording(void)
{
    TEST_ASSERT_TRUE(b_RecordCtrl_Update(&s_ctrl, true));
    TEST_ASSERT_TRUE(b_RecordCtrl_Update(&s_ctrl, false));  /* stays on between presses */
    TEST_ASSERT_FALSE(b_RecordCtrl_Update(&s_ctrl, true));
    TEST_ASSERT_FALSE(b_RecordCtrl_Update(&s_ctrl, false));
}

void test_Null_state_is_safe(void)
{
    vd_RecordCtrl_Init(NULL);
    TEST_ASSERT_FALSE(b_RecordCtrl_Update(NULL, true));
    TEST_ASSERT_FALSE(b_RecordCtrl_IsArmed(NULL));
}
