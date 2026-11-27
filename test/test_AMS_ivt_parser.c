/**
 * @file    test_AMS_ivt_parser.c
 * @brief   Unit tests for Algorithms/AMS_ivt_parser.c — pure, no mocks.
 *          Literal wire bytes (big endian) from the IVT-S datasheet 1.03, 8.2.
 */

#include "unity.h"
#include "Algorithms/AMS_ivt_parser.h"
#include <string.h>

TEST_SOURCE_FILE("Algorithms/AMS_ivt_parser.c")

static IvtResult_t s_result;

void setUp(void) { (void)memset(&s_result, 0xA5, sizeof(s_result)); }
void tearDown(void) {}

void test_Datasheet_example_U1_35000_mV(void)
{
    const uint8_t aui8_frame[6] = {0x01U, 0x05U, 0x00U, 0x00U, 0x88U, 0xB8U};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 6U, &s_result));
    TEST_ASSERT_EQUAL_HEX8(0x01U, s_result.ui8_mux);
    TEST_ASSERT_EQUAL_UINT8(5U, s_result.ui8_counter);
    TEST_ASSERT_EQUAL_HEX8(0x00U, s_result.ui8_state_bits);
    TEST_ASSERT_EQUAL_INT32(35000, s_result.i32_value);
}

void test_Positive_current_in_mA(void)
{
    /* I, counter 3: 0x0001E240 = 123456 mA */
    const uint8_t aui8_frame[6] = {0x00U, 0x03U, 0x00U, 0x01U, 0xE2U, 0x40U};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 6U, &s_result));
    TEST_ASSERT_EQUAL_HEX8(0x00U, s_result.ui8_mux);
    TEST_ASSERT_EQUAL_INT32(123456, s_result.i32_value);
}

void test_Negative_current_in_mA(void)
{
    /* 0xFFFFFF9C = -100 mA */
    const uint8_t aui8_frame[6] = {0x00U, 0x0FU, 0xFFU, 0xFFU, 0xFFU, 0x9CU};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 6U, &s_result));
    TEST_ASSERT_EQUAL_UINT8(15U, s_result.ui8_counter);
    TEST_ASSERT_EQUAL_INT32(-100, s_result.i32_value);
}

void test_Int32_extremes(void)
{
    const uint8_t aui8_max[6] = {0x00U, 0x00U, 0x7FU, 0xFFU, 0xFFU, 0xFFU};
    const uint8_t aui8_min[6] = {0x00U, 0x00U, 0x80U, 0x00U, 0x00U, 0x00U};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_max, 6U, &s_result));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, s_result.i32_value);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_min, 6U, &s_result));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, s_result.i32_value);
}

void test_State_bits_come_from_the_high_nibble_of_DB1(void)
{
    const uint8_t aui8_state[4] = {0x1AU, 0x2AU, 0x4AU, 0x8AU};   /* counter 10 in every frame */
    const uint8_t aui8_expected[4] = {CAN_IVT_STATE_OVERCURRENT, CAN_IVT_STATE_RESULT_INVALID,
                                      CAN_IVT_STATE_ANY_MEAS_ERROR, CAN_IVT_STATE_SYSTEM_ERROR};
    for (int i = 0; i < 4; i++) {
        const uint8_t aui8_frame[6] = {0x00U, aui8_state[i], 0x00U, 0x00U, 0x00U, 0x00U};
        TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 6U, &s_result));
        TEST_ASSERT_EQUAL_HEX8(aui8_expected[i], s_result.ui8_state_bits);
        TEST_ASSERT_EQUAL_UINT8(10U, s_result.ui8_counter);
    }
    const uint8_t aui8_all[6] = {0x00U, 0xF0U, 0x00U, 0x00U, 0x00U, 0x00U};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_all, 6U, &s_result));
    TEST_ASSERT_EQUAL_HEX8(0x0FU, s_result.ui8_state_bits);
    TEST_ASSERT_EQUAL_UINT8(0U, s_result.ui8_counter);
}

void test_Longer_frame_is_accepted_extra_bytes_ignored(void)
{
    const uint8_t aui8_frame[8] = {0x00U, 0x01U, 0x00U, 0x00U, 0x00U, 0x64U, 0xEEU, 0xEEU};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 8U, &s_result));
    TEST_ASSERT_EQUAL_INT32(100, s_result.i32_value);
}

void test_Every_failure_leaves_the_output_untouched(void)
{
    const uint8_t aui8_ok[6]  = {0x00U, 0x01U, 0x00U, 0x00U, 0x00U, 0x01U};
    const uint8_t aui8_mux[6] = {0x08U, 0x01U, 0x00U, 0x00U, 0x00U, 0x01U};
    const uint8_t aui8_bf[6]  = {0xBFU, 0x00U, 0x05U, 0x11U, 0x22U, 0x33U};  /* alive message on 0x511 */
    IvtResult_t before;
    (void)memcpy(&before, &s_result, sizeof(before));

    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_IvtParser_ParseResult(aui8_ok, 5U, &s_result));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_IvtParser_ParseResult(aui8_ok, 0U, &s_result));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_ParseResult(aui8_mux, 6U, &s_result));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_ParseResult(aui8_bf, 6U, &s_result));
    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_IvtParser_ParseResult(NULL, 6U, &s_result));
    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_IvtParser_ParseResult(aui8_ok, 6U, NULL));
    TEST_ASSERT_EQUAL_MEMORY(&before, &s_result, sizeof(before));
}

void test_Mux_7_is_the_last_valid_channel(void)
{
    const uint8_t aui8_frame[6] = {0x07U, 0x00U, 0x00U, 0x00U, 0x00U, 0x2AU};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_ParseResult(aui8_frame, 6U, &s_result));
    TEST_ASSERT_EQUAL_HEX8(0x07U, s_result.ui8_mux);
}

void test_FramesLost_from_the_4bit_counter(void)
{
    TEST_ASSERT_EQUAL_UINT8(0U,  ui8_IvtParser_FramesLost(4U, 5U));
    TEST_ASSERT_EQUAL_UINT8(0U,  ui8_IvtParser_FramesLost(15U, 0U));   /* wrap */
    TEST_ASSERT_EQUAL_UINT8(2U,  ui8_IvtParser_FramesLost(4U, 7U));
    TEST_ASSERT_EQUAL_UINT8(1U,  ui8_IvtParser_FramesLost(14U, 0U));   /* 15 missing */
    TEST_ASSERT_EQUAL_UINT8(15U, ui8_IvtParser_FramesLost(9U, 9U));    /* repeat */
    TEST_ASSERT_EQUAL_UINT8(14U, ui8_IvtParser_FramesLost(5U, 4U));
}

/* --- e_IvtParser_Apply(0x521): current frame -> pack current state --- */

void test_ApplyCurrent_first_frame_sets_value_and_flags_without_loss(void)
{
    AMS_PackCurrent_Data_t state = {0};
    const uint8_t aui8_frame[6] = {0x00U, 0x37U, 0xFFU, 0xFFU, 0xFCU, 0x18U};  /* state 0x3, counter 7, -1000 mA */

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x521U, aui8_frame, 6U, &state));
    TEST_ASSERT_EQUAL_INT32(-1000, state.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_HEX8(0x03U, state.ui8_state_bits);
    TEST_ASSERT_TRUE(state.b_overcurrent);
    TEST_ASSERT_TRUE(state.b_result_invalid);
    TEST_ASSERT_FALSE(state.b_measurement_error);
    TEST_ASSERT_FALSE(state.b_system_error);
    TEST_ASSERT_EQUAL_UINT32(1U, state.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT32(0U, state.ui32_frames_lost);   /* first frame: no previous counter */
    TEST_ASSERT_EQUAL_UINT8(7U, state.ui8_last_counter);
    TEST_ASSERT_EQUAL_HEX8(CAN_IVT_SEEN_CURRENT, state.ui8_results_seen_mask);
}

void test_ApplyCurrent_counts_lost_frames_and_clears_flags(void)
{
    AMS_PackCurrent_Data_t state = {0};
    const uint8_t aui8_f14[6] = {0x00U, 0xCEU, 0x00U, 0x00U, 0x00U, 0x01U};  /* state 0xC, counter 14 */
    const uint8_t aui8_f15[6] = {0x00U, 0x0FU, 0x00U, 0x00U, 0x00U, 0x02U};  /* counter 15 */
    const uint8_t aui8_f02[6] = {0x00U, 0x02U, 0x00U, 0x00U, 0x00U, 0x03U};  /* counter 2: 0 and 1 lost */

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x521U, aui8_f14, 6U, &state));
    TEST_ASSERT_TRUE(state.b_measurement_error);
    TEST_ASSERT_TRUE(state.b_system_error);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x521U, aui8_f15, 6U, &state));
    TEST_ASSERT_FALSE(state.b_measurement_error);
    TEST_ASSERT_FALSE(state.b_system_error);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x521U, aui8_f02, 6U, &state));
    TEST_ASSERT_EQUAL_UINT32(3U, state.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT32(2U, state.ui32_frames_lost);
    TEST_ASSERT_EQUAL_INT32(3, state.i32_pack_current_mA);
}

void test_ApplyCurrent_rejects_other_channels_and_bad_frames_untouched(void)
{
    AMS_PackCurrent_Data_t state = { .i32_pack_current_mA = 42, .ui32_frames_rx = 9U };
    const uint8_t aui8_u1[6]  = {0x01U, 0x05U, 0x00U, 0x00U, 0x88U, 0xB8U};
    const uint8_t aui8_cur[6] = {0x00U, 0x05U, 0x00U, 0x00U, 0x00U, 0x01U};

    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_Apply(0x521U, aui8_u1, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_IvtParser_Apply(0x521U, aui8_cur, 5U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_IvtParser_Apply(0x521U, NULL, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_IvtParser_Apply(0x521U, aui8_cur, 6U, NULL));
    TEST_ASSERT_EQUAL_INT32(42, state.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_UINT32(9U, state.ui32_frames_rx);
}

/* --- e_IvtParser_Apply(0x525 / 0x527): temperature and charge counter --- */

void test_Apply_temperature_tenths_of_degC_to_cC(void)
{
    AMS_PackCurrent_Data_t state = { .i32_pack_current_mA = 42, .ui32_frames_rx = 3U, .ui8_last_counter = 2U };
    const uint8_t aui8_t[6]   = {0x04U, 0x01U, 0x00U, 0x00U, 0x00U, 0xFBU};  /* 251 = 25.1 degC */
    const uint8_t aui8_neg[6] = {0x04U, 0x02U, 0xFFU, 0xFFU, 0xFEU, 0x0CU};  /* -500 = -50.0 degC */

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x525U, aui8_t, 6U, &state));
    TEST_ASSERT_EQUAL_INT16(2510, state.i16_sensor_temp_cC);
    TEST_ASSERT_EQUAL_HEX8(CAN_IVT_SEEN_TEMPERATURE, state.ui8_results_seen_mask);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x525U, aui8_neg, 6U, &state));
    TEST_ASSERT_EQUAL_INT16(-5000, state.i16_sensor_temp_cC);
    /* the current's value, counters and state are not touched by a temperature frame */
    TEST_ASSERT_EQUAL_INT32(42, state.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_UINT32(3U, state.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT8(2U, state.ui8_last_counter);
}

void test_Apply_temperature_saturates_to_int16(void)
{
    AMS_PackCurrent_Data_t state = {0};
    const uint8_t aui8_hot[6]  = {0x04U, 0x00U, 0x7FU, 0xFFU, 0xFFU, 0xFFU};  /* INT32_MAX */
    const uint8_t aui8_cold[6] = {0x04U, 0x00U, 0x80U, 0x00U, 0x00U, 0x00U};  /* INT32_MIN */

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x525U, aui8_hot, 6U, &state));
    TEST_ASSERT_EQUAL_INT16(INT16_MAX, state.i16_sensor_temp_cC);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x525U, aui8_cold, 6U, &state));
    TEST_ASSERT_EQUAL_INT16(INT16_MIN, state.i16_sensor_temp_cC);
}

void test_Apply_charge_counter_in_As_both_signs(void)
{
    AMS_PackCurrent_Data_t state = {0};
    const uint8_t aui8_pos[6] = {0x06U, 0x03U, 0x00U, 0x04U, 0x93U, 0xE0U};  /* 300000 As = 83.3 Ah */
    const uint8_t aui8_neg[6] = {0x06U, 0x04U, 0xFFU, 0xFFU, 0xFFU, 0xFFU};  /* -1 As */

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x527U, aui8_pos, 6U, &state));
    TEST_ASSERT_EQUAL_INT32(300000, state.i32_charge_As);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x527U, aui8_neg, 6U, &state));
    TEST_ASSERT_EQUAL_INT32(-1, state.i32_charge_As);
    TEST_ASSERT_EQUAL_HEX8(CAN_IVT_SEEN_CHARGE, state.ui8_results_seen_mask);
    TEST_ASSERT_EQUAL_UINT32(0U, state.ui32_frames_rx);
}

void test_Apply_seen_mask_accumulates_over_channels(void)
{
    AMS_PackCurrent_Data_t state = {0};
    const uint8_t aui8_i[6]  = {0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};
    const uint8_t aui8_t[6]  = {0x04U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};
    const uint8_t aui8_as[6] = {0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x521U, aui8_i, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x525U, aui8_t, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_IvtParser_Apply(0x527U, aui8_as, 6U, &state));
    TEST_ASSERT_EQUAL_HEX8(CAN_IVT_SEEN_CURRENT | CAN_IVT_SEEN_TEMPERATURE | CAN_IVT_SEEN_CHARGE,
                           state.ui8_results_seen_mask);
}

void test_Apply_mux_must_match_the_id_and_unknown_ids_are_refused(void)
{
    AMS_PackCurrent_Data_t state = { .i16_sensor_temp_cC = 7, .i32_charge_As = 8 };
    const uint8_t aui8_current[6] = {0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};
    const uint8_t aui8_t[6]       = {0x04U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U};

    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_Apply(0x525U, aui8_current, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_Apply(0x527U, aui8_t, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_CONTENT, e_IvtParser_Apply(0x521U, aui8_t, 6U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_IvtParser_Apply(0x525U, aui8_t, 5U, &state));
    TEST_ASSERT_EQUAL(CAN_PARSE_UNKNOWN_ID,  e_IvtParser_Apply(0x526U, aui8_t, 6U, &state));   /* W: not used */
    TEST_ASSERT_EQUAL(CAN_PARSE_UNKNOWN_ID,  e_IvtParser_Apply(0x181U, aui8_t, 6U, &state));
    TEST_ASSERT_EQUAL_INT16(7, state.i16_sensor_temp_cC);
    TEST_ASSERT_EQUAL_INT32(8, state.i32_charge_As);
    TEST_ASSERT_EQUAL_HEX8(0x00U, state.ui8_results_seen_mask);
}
