/**
 * @file    test_AMS_gps_algorithms.c
 * @brief   Unit tests for Algorithms/AMS_gps_algorithms.c — pure, no mocks
 *          needed (no hardware/RTOS dependency).
 */

#include "unity.h"
#include "Algorithms/AMS_gps_algorithms.h"
#include <string.h>

TEST_SOURCE_FILE("Algorithms/AMS_gps_algorithms.c")

void setUp(void) {}
void tearDown(void) {}

/* =========================================================================
 * GPS_ApplyRmcFrame — status 'A'
 * ========================================================================= */

/* Known-value conversion: 43 deg 12.345 min -> 43.205750 deg (x1,000,000).
 * 12.345 / 60 = 0.205750 exactly, chosen so the division is exact and the
 * test isn't sensitive to integer-truncation edge cases. */
void test_ApplyRmcFrame_valid_fix_converts_latitude_correctly(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.latitude.value = 4312345;
    frame.latitude.scale = 1000;   /* DDMM.MMM: 4312.345 */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_INT32(43205750, out.i32_latitude_udeg);
}

void test_ApplyRmcFrame_valid_fix_converts_longitude_correctly(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.longitude.value = 200000;
    frame.longitude.scale = 1000;  /* DDDMM.MMMM: 200.000 -> 2 deg 0.000 min */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_INT32(2000000, out.i32_longitude_udeg);
}

/* South / West: minmea hands over a negative value; degrees and minutes
 * must both carry the sign (C truncates toward zero for / and %). */
void test_ApplyRmcFrame_valid_fix_south_west_are_negative(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.latitude.value  = -4312345;
    frame.latitude.scale  = 1000;
    frame.longitude.value = -34222800; /* 00342.22800 W (simulator vector) */
    frame.longitude.scale = 100000;

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_INT32(-43205750, out.i32_latitude_udeg);
    TEST_ASSERT_EQUAL_INT32(-3703800,  out.i32_longitude_udeg);
}

/* Speed: knots -> km/h x1000. 5.2 kn * 1.852 = 9.6304 km/h -> 9630. */
void test_ApplyRmcFrame_valid_fix_converts_speed_to_kmh(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.speed.value = 52;
    frame.speed.scale = 10;  /* 5.2 knots */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_INT32(9630, out.i32_vel_kmh_x1000);
}

void test_ApplyRmcFrame_valid_fix_converts_course_to_cdeg(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.course.value = 844;
    frame.course.scale = 10;  /* 84.4 deg */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_UINT16(8440, out.ui16_course_cdeg);
}

/* 359.996 rounds to 360.00 -> must wrap to 0, not 36000 */
void test_ApplyRmcFrame_course_rounding_to_360_wraps_to_zero(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.course.value = 359996;
    frame.course.scale = 1000;

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_UINT16(0, out.ui16_course_cdeg);
}

/* A negative course (not sent by u-blox, but legal for the parser) is
 * brought into 0..35999 instead of wrapping through uint16 */
void test_ApplyRmcFrame_negative_course_wraps_into_range(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.course.value = -50;
    frame.course.scale = 10;  /* -5.0 deg == 355.0 deg */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_UINT16(35500, out.ui16_course_cdeg);
}

/* Empty course field (scale 0) keeps the last known course */
void test_ApplyRmcFrame_empty_course_keeps_previous_value(void)
{
    GPS_Data_t current = {0};
    current.ui16_course_cdeg = 12345;

    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_UINT16(12345, out.ui16_course_cdeg);
}

void test_ApplyRmcFrame_valid_fix_sets_time_date_and_tick(void)
{
    GPS_Data_t current = {0};
    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.time.hours        = 12;
    frame.time.minutes      = 34;
    frame.time.seconds      = 56;
    frame.time.microseconds = 250000;
    frame.date.day   = 28;
    frame.date.month = 9;
    frame.date.year  = 26;   /* RMC ddmmyy */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 999000);

    TEST_ASSERT_EQUAL_UINT8(12, out.ui8_hour);
    TEST_ASSERT_EQUAL_UINT8(34, out.ui8_minute);
    TEST_ASSERT_EQUAL_UINT8(56, out.ui8_second);
    TEST_ASSERT_EQUAL_UINT16(250, out.ui16_millisecond);
    TEST_ASSERT_EQUAL_UINT8(28, out.ui8_day);
    TEST_ASSERT_EQUAL_UINT8(9, out.ui8_month);
    TEST_ASSERT_EQUAL_UINT16(2026, out.ui16_year);
    TEST_ASSERT_EQUAL_UINT32(999000, out.ui32_last_fix_tick_ms);
    TEST_ASSERT_TRUE(out.b_fix_valid);
}

/* =========================================================================
 * GPS_ApplyRmcFrame — status 'V'
 * ========================================================================= */

/* Invalid frame: b_fix_valid is cleared and speed set to 0. Position,
 * course, time, date and tick are preserved as the last known state. */
void test_ApplyRmcFrame_invalid_fix_clears_valid_flag_and_speed_keeps_position(void)
{
    GPS_Data_t current = {0};
    current.b_fix_valid           = true;
    current.i32_latitude_udeg     = 111;
    current.i32_longitude_udeg    = 222;
    current.i32_vel_kmh_x1000     = 333;
    current.ui16_course_cdeg      = 444;
    current.ui8_hour              = 11;
    current.ui16_year             = 2026;
    current.ui32_last_fix_tick_ms = 4000;
    current.ui32_last_tick_ms     = 4000;

    struct minmea_sentence_rmc frame = {0};
    frame.valid = false;
    frame.latitude.value = 999;   /* must be ignored */
    frame.latitude.scale = 1;
    frame.time.hours     = 23;

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 5000);

    TEST_ASSERT_FALSE(out.b_fix_valid);
    TEST_ASSERT_EQUAL_INT32(0, out.i32_vel_kmh_x1000);
    TEST_ASSERT_EQUAL_INT32(111, out.i32_latitude_udeg);
    TEST_ASSERT_EQUAL_INT32(222, out.i32_longitude_udeg);
    TEST_ASSERT_EQUAL_UINT16(444, out.ui16_course_cdeg);
    TEST_ASSERT_EQUAL_UINT8(11, out.ui8_hour);
    TEST_ASSERT_EQUAL_UINT16(2026, out.ui16_year);
    TEST_ASSERT_EQUAL_UINT32(4000, out.ui32_last_fix_tick_ms);
    TEST_ASSERT_EQUAL_UINT32(1, out.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(1000, out.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(1000, out.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(5000, out.ui32_last_tick_ms);
}

void test_ApplyRmcFrame_invalid_fix_successive_frames_accumulate_duration_without_incrementing_drop_count(void)
{
    GPS_Data_t current = {0};
    current.b_fix_valid            = true;
    current.ui32_last_fix_tick_ms  = 1000;
    current.ui32_last_tick_ms      = 1000;
    current.ui32_lost_fix_count    = 0;
    current.ui32_no_fix_duration_ms = 0;

    struct minmea_sentence_rmc frame_v = {0};
    frame_v.valid = false;

    /* First 'V' frame at 1100 ms: transition from true -> false */
    GPS_Data_t out1 = GPS_ApplyRmcFrame(current, &frame_v, 1100);
    TEST_ASSERT_FALSE(out1.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(1, out1.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(100, out1.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(100, out1.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(1100, out1.ui32_last_tick_ms);

    /* Second 'V' frame at 1250 ms: already false -> count stays 1, duration accumulates */
    GPS_Data_t out2 = GPS_ApplyRmcFrame(out1, &frame_v, 1250);
    TEST_ASSERT_FALSE(out2.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(1, out2.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(250, out2.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(250, out2.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(1250, out2.ui32_last_tick_ms);
}

void test_ApplyRmcFrame_recovering_fix_resets_current_no_fix_and_preserves_total_duration(void)
{
    GPS_Data_t current = {0};
    current.b_fix_valid             = false;
    current.ui32_lost_fix_count     = 1;
    current.ui32_current_no_fix_ms  = 250;
    current.ui32_no_fix_duration_ms = 250;
    current.ui32_last_tick_ms       = 1250;

    struct minmea_sentence_rmc frame_a = {0};
    frame_a.valid = true;

    /* 'A' frame arrives at 1350 ms: fix recovered */
    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame_a, 1350);
    TEST_ASSERT_TRUE(out.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(1, out.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(0, out.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(350, out.ui32_no_fix_duration_ms); /* 250 + 100 final delta */
    TEST_ASSERT_EQUAL_UINT32(1350, out.ui32_last_fix_tick_ms);
    TEST_ASSERT_EQUAL_UINT32(1350, out.ui32_last_tick_ms);

    /* Subsequent 'A' frame at 1450 ms: duration does not accumulate while healthy */
    GPS_Data_t out2 = GPS_ApplyRmcFrame(out, &frame_a, 1450);
    TEST_ASSERT_TRUE(out2.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(1, out2.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(0, out2.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(350, out2.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(1450, out2.ui32_last_tick_ms);
}

void test_ApplyRmcFrame_boot_invalid_frame_does_not_increment_lost_fix_count(void)
{
    GPS_Data_t boot_state = {0}; /* b_fix_valid == false, ui32_last_tick_ms == 0 */

    struct minmea_sentence_rmc frame_v = {0};
    frame_v.valid = false;

    GPS_Data_t out = GPS_ApplyRmcFrame(boot_state, &frame_v, 500);
    TEST_ASSERT_FALSE(out.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(0, out.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(0, out.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(0, out.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(500, out.ui32_last_tick_ms);
}

/* Guard: scale == 0 means "no data" in minmea's convention — must not
 * divide by zero, and must leave the field untouched. */
void test_ApplyRmcFrame_zero_scale_leaves_latitude_untouched(void)
{
    GPS_Data_t current = {0};
    current.i32_latitude_udeg = 42;

    struct minmea_sentence_rmc frame = {0};
    frame.valid = true;
    frame.latitude.value = 12345;
    frame.latitude.scale = 0; /* "unknown" per minmea convention */

    GPS_Data_t out = GPS_ApplyRmcFrame(current, &frame, 1000);

    TEST_ASSERT_EQUAL_INT32(42, out.i32_latitude_udeg);
}

/* =========================================================================
 * GPS_ApplyTimeout
 * ========================================================================= */

void test_ApplyTimeout_clears_valid_and_speed_keeps_position(void)
{
    GPS_Data_t current = {0};
    current.b_fix_valid           = true;
    current.i32_latitude_udeg     = 43123456;
    current.i32_longitude_udeg    = -2987654;
    current.i32_vel_kmh_x1000     = 50000;
    current.ui16_course_cdeg      = 18000;
    current.ui32_last_fix_tick_ms = 12345;
    current.ui32_last_tick_ms     = 12345;

    GPS_Data_t out = GPS_ApplyTimeout(current, 14345);

    TEST_ASSERT_FALSE(out.b_fix_valid);
    TEST_ASSERT_EQUAL_INT32(0, out.i32_vel_kmh_x1000);
    TEST_ASSERT_EQUAL_INT32(43123456, out.i32_latitude_udeg);
    TEST_ASSERT_EQUAL_INT32(-2987654, out.i32_longitude_udeg);
    TEST_ASSERT_EQUAL_UINT16(18000, out.ui16_course_cdeg);
    TEST_ASSERT_EQUAL_UINT32(12345, out.ui32_last_fix_tick_ms);
    TEST_ASSERT_EQUAL_UINT32(1, out.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(2000, out.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(2000, out.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(14345, out.ui32_last_tick_ms);
}

void test_ApplyTimeout_successive_timeouts_accumulate_duration(void)
{
    GPS_Data_t current = {0};
    current.b_fix_valid             = false;
    current.ui32_lost_fix_count     = 1;
    current.ui32_current_no_fix_ms  = 2000;
    current.ui32_no_fix_duration_ms = 2000;
    current.ui32_last_tick_ms       = 14345;

    GPS_Data_t out = GPS_ApplyTimeout(current, 14845);

    TEST_ASSERT_FALSE(out.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT32(1, out.ui32_lost_fix_count);
    TEST_ASSERT_EQUAL_UINT32(2500, out.ui32_current_no_fix_ms);
    TEST_ASSERT_EQUAL_UINT32(2500, out.ui32_no_fix_duration_ms);
    TEST_ASSERT_EQUAL_UINT32(14845, out.ui32_last_tick_ms);
}

/* =========================================================================
 * b_GPS_BurstContainsRmc (ISR pre-filter)
 * ========================================================================= */

static bool prv_burst(const char *s)
{
    return b_GPS_BurstContainsRmc((const uint8_t *)s, (uint16_t)strlen(s));
}

void test_BurstContainsRmc_accepts_gn_and_gp_talkers(void)
{
    TEST_ASSERT_TRUE(prv_burst("$GNRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,,,A*00\r\n"));
    TEST_ASSERT_TRUE(prv_burst("$GPRMC,123519,V,,,,,,,230394,,,N*00\r\n"));
}

void test_BurstContainsRmc_rejects_txt_and_other_sentences(void)
{
    TEST_ASSERT_FALSE(prv_burst("$GNTXT,01,01,02,u-blox AG - www.u-blox.com*4E\r\n"));
    TEST_ASSERT_FALSE(prv_burst("$GPGGA,143000.500,4025.0080,N,00342.2280,W,1,09,0.9,650.5,M,0.0,M,,*00\r\n"
                                "$GPVTG,180.00,T,,M,27.00,N,50.00,K,A*00\r\n"));
}

/* RMC not first in the burst (simulator sends several sentences back-to-back) */
void test_BurstContainsRmc_finds_rmc_mid_burst(void)
{
    TEST_ASSERT_TRUE(prv_burst("$GPGGA,1*00\r\n$GPRMC,1*00\r\n$GPVTG,1*00\r\n"));
}

/* Header exactly at the end of the buffer, and one byte short of it */
void test_BurstContainsRmc_header_at_buffer_edge(void)
{
    TEST_ASSERT_TRUE(prv_burst("xx$GNRMC"));
    TEST_ASSERT_FALSE(b_GPS_BurstContainsRmc((const uint8_t *)"xx$GNRMC", 7));
}

void test_BurstContainsRmc_null_or_short_buffer_is_rejected(void)
{
    TEST_ASSERT_FALSE(b_GPS_BurstContainsRmc(NULL, 100));
    TEST_ASSERT_FALSE(prv_burst("$GNRM"));
    TEST_ASSERT_FALSE(prv_burst(""));
}

/* =========================================================================
 * p_GPS_NextSentence — burst splitter
 * ========================================================================= */

void test_NextSentence_splits_back_to_back_sentences(void)
{
    char burst[] = "$GNRMC,a*00\r\n$GNGGA,b*00\r\n";
    char *cursor = burst;

    TEST_ASSERT_EQUAL_STRING("$GNRMC,a*00\r", p_GPS_NextSentence(&cursor));
    TEST_ASSERT_EQUAL_STRING("$GNGGA,b*00\r", p_GPS_NextSentence(&cursor));
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
}

void test_NextSentence_last_sentence_without_newline_is_returned(void)
{
    char burst[] = "$GNRMC,a*00\r\n$GNRMC,partial";
    char *cursor = burst;

    TEST_ASSERT_EQUAL_STRING("$GNRMC,a*00\r", p_GPS_NextSentence(&cursor));
    TEST_ASSERT_EQUAL_STRING("$GNRMC,partial", p_GPS_NextSentence(&cursor));
    TEST_ASSERT_NULL(cursor);
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
}

void test_NextSentence_skips_garbage_before_dollar(void)
{
    char burst[] = "xx\r\n\x01$GNRMC,a*00\n";
    char *cursor = burst;

    TEST_ASSERT_EQUAL_STRING("$GNRMC,a*00", p_GPS_NextSentence(&cursor));
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
}

void test_NextSentence_no_dollar_or_empty_returns_null(void)
{
    char garbage[] = "no sentence here\r\n";
    char empty[]   = "";
    char *cursor = garbage;
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
    TEST_ASSERT_NULL(cursor);

    cursor = empty;
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
}

void test_NextSentence_null_cursor_returns_null(void)
{
    char *cursor = NULL;
    TEST_ASSERT_NULL(p_GPS_NextSentence(NULL));
    TEST_ASSERT_NULL(p_GPS_NextSentence(&cursor));
}
