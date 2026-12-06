/**
 * @file    test_AMS_log_file_list.c
 * @brief   Unit tests for Algorithms/AMS_log_file_list.c (FILES page list).
 */

#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "Algorithms/AMS_log_file_list.h"

TEST_SOURCE_FILE("Algorithms/AMS_log_file_list.c")

/* FAT date / time fields as FatFs stores them */
static uint16_t prv_fat_date(uint16_t year, uint8_t month, uint8_t day)
{
    return (uint16_t)(((year - 1980U) << 9) | ((uint16_t)month << 5) | day);
}

static uint16_t prv_fat_time(uint8_t hour, uint8_t minute, uint8_t second)
{
    return (uint16_t)(((uint16_t)hour << 11) | ((uint16_t)minute << 5) | (second / 2U));
}

static LogFileEntry_t prv_parsed(const char *s_name)
{
    LogFileEntry_t entry;
    TEST_ASSERT_TRUE_MESSAGE(b_LogFileList_ParseName(s_name, &entry), s_name);
    return entry;
}

void setUp(void) {}
void tearDown(void) {}

/* ---------------------------------------------------------------- names */

void test_ParseName_reads_the_gps_start_time_of_a_dated_file(void)
{
    const LogFileEntry_t entry = prv_parsed("20261212_104205.bin");
    TEST_ASSERT_TRUE(entry.b_has_time);
    TEST_ASSERT_EQUAL_UINT16(2026, entry.ui16_year);
    TEST_ASSERT_EQUAL_UINT8(12, entry.ui8_month);
    TEST_ASSERT_EQUAL_UINT8(12, entry.ui8_day);
    TEST_ASSERT_EQUAL_UINT8(10, entry.ui8_hour);
    TEST_ASSERT_EQUAL_UINT8(42, entry.ui8_minute);
    TEST_ASSERT_EQUAL_UINT8(5, entry.ui8_second);
    TEST_ASSERT_EQUAL_UINT16(0, entry.ui16_index);
    TEST_ASSERT_FALSE(entry.b_recording);
    TEST_ASSERT_EQUAL_UINT32(0, entry.ui32_size_B);
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_NONE, entry.e_duration);
}

void test_ParseName_reads_the_collision_suffix_and_upper_case_extension(void)
{
    const LogFileEntry_t entry = prv_parsed("20261212_104205_12.BIN");
    TEST_ASSERT_TRUE(entry.b_has_time);
    TEST_ASSERT_EQUAL_UINT16(12, entry.ui16_index);
}

void test_ParseName_reads_a_session_file_without_time(void)
{
    const LogFileEntry_t entry = prv_parsed("session_007.bin");
    TEST_ASSERT_FALSE(entry.b_has_time);
    TEST_ASSERT_EQUAL_UINT16(7, entry.ui16_index);
}

void test_ParseName_rejects_other_files(void)
{
    static const char *const names[] = {
        "notes.txt", "20261212_104205.txt", "20261212-104205.bin", "2026121_1042050.bin",
        "20261312_104205.bin", "20261200_104205.bin", "20261212_244205.bin", "20261212_106005.bin",
        "20231212_104205.bin", "20261212_104205_.bin", "20261212_104205_1234.bin",
        "20261212_104205x.bin", "session_.bin", "session_1234.bin", "session_007.bink",
        "session_00a.bin", "SESSION_007.bin", "a.bin", ""
    };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        LogFileEntry_t entry;
        entry.ui16_index = 99;
        TEST_ASSERT_FALSE_MESSAGE(b_LogFileList_ParseName(names[i], &entry), names[i]);
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(0, entry.ui16_index, names[i]);   /* zeroed */
    }
}

void test_ParseName_rejects_NULL(void)
{
    LogFileEntry_t entry;
    TEST_ASSERT_FALSE(b_LogFileList_ParseName(NULL, &entry));
    TEST_ASSERT_FALSE(b_LogFileList_ParseName("session_001.bin", NULL));
}

/* ----------------------------------------------------------------- list */

void test_InsertSorted_keeps_newest_first_with_sessions_last(void)
{
    LogFileList_t list;
    vd_LogFileList_Clear(&list);
    LogFileEntry_t e = prv_parsed("session_002.bin");
    vd_LogFileList_InsertSorted(&list, &e);
    e = prv_parsed("20261212_104205.bin");
    vd_LogFileList_InsertSorted(&list, &e);
    e = prv_parsed("session_005.bin");
    vd_LogFileList_InsertSorted(&list, &e);
    e = prv_parsed("20261212_150000.bin");
    vd_LogFileList_InsertSorted(&list, &e);
    e = prv_parsed("20261212_104205_1.bin");   /* same second, later */
    vd_LogFileList_InsertSorted(&list, &e);
    e = prv_parsed("20251212_235959.bin");
    vd_LogFileList_InsertSorted(&list, &e);

    TEST_ASSERT_EQUAL_UINT8(6, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(6, list.ui16_total_files);
    TEST_ASSERT_EQUAL_UINT8(15, list.entries[0].ui8_hour);
    TEST_ASSERT_EQUAL_UINT16(1, list.entries[1].ui16_index);
    TEST_ASSERT_EQUAL_UINT16(0, list.entries[2].ui16_index);
    TEST_ASSERT_EQUAL_UINT8(10, list.entries[2].ui8_hour);
    TEST_ASSERT_EQUAL_UINT16(2025, list.entries[3].ui16_year);
    TEST_ASSERT_FALSE(list.entries[4].b_has_time);
    TEST_ASSERT_EQUAL_UINT16(5, list.entries[4].ui16_index);
    TEST_ASSERT_EQUAL_UINT16(2, list.entries[5].ui16_index);
}

void test_InsertSorted_drops_the_oldest_when_full_and_counts_every_file(void)
{
    LogFileList_t list;
    vd_LogFileList_Clear(&list);
    char s_name[32];
    for (uint8_t minute = 0; minute < 12; minute++) {
        (void)snprintf(s_name, sizeof(s_name), "20261212_10%02u00.bin", (unsigned)minute);
        LogFileEntry_t e = prv_parsed(s_name);
        vd_LogFileList_InsertSorted(&list, &e);
    }
    LogFileEntry_t old = prv_parsed("20240101_000000.bin");
    vd_LogFileList_InsertSorted(&list, &old);   /* older than all: not kept */

    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_LIST_MAX, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(13, list.ui16_total_files);
    TEST_ASSERT_EQUAL_UINT8(11, list.entries[0].ui8_minute);
    TEST_ASSERT_EQUAL_UINT8(4, list.entries[LOG_FILE_LIST_MAX - 1U].ui8_minute);
}

void test_PushNewest_puts_the_recording_file_on_top_even_without_time(void)
{
    LogFileList_t list;
    vd_LogFileList_Clear(&list);
    for (uint8_t i = 0; i < LOG_FILE_LIST_MAX; i++) {
        LogFileEntry_t e = prv_parsed("20261212_104205.bin");
        e.ui16_index = i;
        vd_LogFileList_InsertSorted(&list, &e);
    }
    LogFileEntry_t now = prv_parsed("session_003.bin");
    now.b_recording = true;
    vd_LogFileList_PushNewest(&list, &now);

    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_LIST_MAX, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(LOG_FILE_LIST_MAX + 1U, list.ui16_total_files);
    TEST_ASSERT_TRUE(list.entries[0].b_recording);
    TEST_ASSERT_FALSE(list.entries[0].b_has_time);
    TEST_ASSERT_EQUAL_UINT16(LOG_FILE_LIST_MAX - 1U, list.entries[1].ui16_index);   /* newest of the old */
    TEST_ASSERT_EQUAL_UINT16(1, list.entries[LOG_FILE_LIST_MAX - 1U].ui16_index);  /* index 0 fell off */
}

void test_PushNewest_into_an_empty_list(void)
{
    LogFileList_t list;
    vd_LogFileList_Clear(&list);
    LogFileEntry_t e = prv_parsed("session_000.bin");
    vd_LogFileList_PushNewest(&list, &e);
    TEST_ASSERT_EQUAL_UINT8(1, list.ui8_count);
}

void test_list_functions_ignore_NULL(void)
{
    LogFileList_t list;
    LogFileEntry_t e = prv_parsed("session_000.bin");
    vd_LogFileList_Clear(NULL);
    vd_LogFileList_Clear(&list);
    vd_LogFileList_InsertSorted(NULL, &e);
    vd_LogFileList_InsertSorted(&list, NULL);
    vd_LogFileList_PushNewest(NULL, &e);
    vd_LogFileList_PushNewest(&list, NULL);
    vd_LogFileList_SetDurationFromFat(NULL, 0, 0);
    TEST_ASSERT_EQUAL_UINT8(0, list.ui8_count);
    TEST_ASSERT_EQUAL_UINT16(0, list.ui16_total_files);
}

void test_total_files_saturates(void)
{
    LogFileList_t list;
    vd_LogFileList_Clear(&list);
    list.ui16_total_files = UINT16_MAX;
    LogFileEntry_t e = prv_parsed("session_000.bin");
    vd_LogFileList_PushNewest(&list, &e);
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, list.ui16_total_files);
}

/* ------------------------------------------------------------- duration */

void test_Duration_is_exact_from_the_fat_time(void)
{
    LogFileEntry_t e = prv_parsed("20261212_104205.bin");
    e.ui32_size_B = 4096u;
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 12), prv_fat_time(10, 54, 10));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(12u * 60u + 5u, e.ui32_duration_s);
}

void test_Duration_crosses_midnight_month_and_leap_day(void)
{
    LogFileEntry_t e = prv_parsed("20281231_235000.bin");
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2029, 1, 1), prv_fat_time(0, 10, 0));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(20u * 60u, e.ui32_duration_s);

    e = prv_parsed("20280228_230000.bin");   /* 2028 is a leap year: 29 Feb exists -> 26 h */
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2028, 3, 1), prv_fat_time(1, 0, 0));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_NONE, e.e_duration);   /* > 1 day: not trusted, empty file */

    e = prv_parsed("20280228_230000.bin");
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2028, 2, 29), prv_fat_time(1, 0, 0));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(2u * 3600u, e.ui32_duration_s);
}

void test_Duration_accepts_the_fat_two_second_step_and_one_day_limit(void)
{
    LogFileEntry_t e = prv_parsed("20261212_104205.bin");   /* odd start, closed at :04 */
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 12), prv_fat_time(10, 42, 4));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(0u, e.ui32_duration_s);

    e = prv_parsed("20261212_104204.bin");                   /* -2 s: not trusted */
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 12), prv_fat_time(10, 42, 2));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_NONE, e.e_duration);

    e = prv_parsed("20261212_104204.bin");                   /* exactly 1 day: kept */
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 13), prv_fat_time(10, 42, 4));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_EXACT, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(LOG_FILE_MAX_EXACT_S, e.ui32_duration_s);

    e = prv_parsed("20261212_104204.bin");                   /* 1 day + 2 s: not trusted */
    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 13), prv_fat_time(10, 42, 6));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_NONE, e.e_duration);
}

void test_Duration_is_estimated_without_a_usable_fat_time(void)
{
    LogFileEntry_t e = prv_parsed("20261212_104205.bin");
    e.ui32_size_B = 60u * LOG_FILE_EST_RATE_B_PER_S;
    vd_LogFileList_SetDurationFromFat(&e, 0u, 0u);                     /* get_fattime() was 0 */
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_ESTIMATED, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(60u, e.ui32_duration_s);

    vd_LogFileList_SetDurationFromFat(&e, prv_fat_date(2026, 12, 12), prv_fat_time(10, 40, 0));   /* before start */
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_ESTIMATED, e.e_duration);

    LogFileEntry_t s = prv_parsed("session_004.bin");                 /* no start time */
    s.ui32_size_B = 2u * LOG_FILE_EST_RATE_B_PER_S;
    vd_LogFileList_SetDurationFromFat(&s, prv_fat_date(2026, 12, 12), prv_fat_time(10, 40, 0));
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_ESTIMATED, s.e_duration);
    TEST_ASSERT_EQUAL_UINT32(2u, s.ui32_duration_s);
}

void test_Duration_is_unknown_for_an_empty_file_without_time(void)
{
    LogFileEntry_t e = prv_parsed("session_004.bin");
    e.ui32_duration_s = 7u;
    vd_LogFileList_SetDurationFromFat(&e, 0u, 0u);
    TEST_ASSERT_EQUAL_UINT8(LOG_FILE_DURATION_NONE, e.e_duration);
    TEST_ASSERT_EQUAL_UINT32(0u, e.ui32_duration_s);
}

/* ------------------------------------------------------------- FAT time */

void test_FatTime_packs_the_date_and_time(void)
{
    const uint32_t ui32_fat = ui32_LogFileList_FatTime(2026, 12, 12, 10, 42, 5);
    TEST_ASSERT_EQUAL_HEX16(prv_fat_date(2026, 12, 12), (uint16_t)(ui32_fat >> 16));
    TEST_ASSERT_EQUAL_HEX16(prv_fat_time(10, 42, 4), (uint16_t)(ui32_fat & 0xFFFFu));   /* 2 s steps */
}

void test_FatTime_is_zero_for_an_invalid_time(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(0, 0, 0, 0, 0, 0));     /* no GPS date */
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2023, 12, 12, 10, 0, 0));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2026, 13, 12, 10, 0, 0));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2026, 12, 32, 10, 0, 0));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2026, 12, 12, 24, 0, 0));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2026, 12, 12, 10, 60, 0));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2026, 12, 12, 10, 0, 60));
    TEST_ASSERT_EQUAL_UINT32(0u, ui32_LogFileList_FatTime(2108, 1, 1, 0, 0, 0));   /* past the FAT range */
}
