/**
 * @file    AMS_log_file_list.c
 * @brief   List of the SD log files for the FILES page. See AMS_log_file_list.h.
 */

#include "Algorithms/AMS_log_file_list.h"
#include <stddef.h>
#include <string.h>

#define DATED_NAME_LEN     15U   /* "YYYYMMDD_HHMMSS"   */
#define SESSION_PREFIX     "session_"
#define SESSION_PREFIX_LEN 8U
#define EXT_LEN            4U    /* ".bin"              */
#define MAX_INDEX          999U
#define SECONDS_PER_DAY    86400

/* =========================================================================
 * PRIVATE HELPERS
 * ========================================================================= */

static bool prv_is_digit(char c)
{
    return (c >= '0') && (c <= '9');
}

/* n digits at s -> *p_value. false if one is not a digit. */
static bool prv_read_digits(const char *s, uint8_t ui8_count, uint32_t *p_value)
{
    uint32_t ui32_value = 0U;
    for (uint8_t i = 0U; i < ui8_count; i++) {
        if (!prv_is_digit(s[i])) {
            return false;
        }
        ui32_value = (ui32_value * 10U) + (uint32_t)(s[i] - '0');
    }
    *p_value = ui32_value;
    return true;
}

static bool prv_is_bin_extension(const char *s)
{
    return (s[0] == '.') &&
           ((s[1] == 'b') || (s[1] == 'B')) &&
           ((s[2] == 'i') || (s[2] == 'I')) &&
           ((s[3] == 'n') || (s[3] == 'N')) &&
           (s[4] == '\0');
}

/* Decimal number of 1..3 digits from s up to ".bin". */
static bool prv_read_index(const char *s, uint16_t *p_index)
{
    size_t len = 0U;
    while (prv_is_digit(s[len])) {
        len++;
    }
    uint32_t ui32_value = 0U;
    if ((len == 0U) || (len > 3U) || !prv_read_digits(s, (uint8_t)len, &ui32_value) ||
        !prv_is_bin_extension(&s[len])) {
        return false;
    }
    *p_index = (uint16_t)ui32_value;
    return true;
}

static bool prv_is_valid_time(uint32_t year, uint32_t month, uint32_t day,
                              uint32_t hour, uint32_t minute, uint32_t second)
{
    return (year >= LOG_FILE_FAT_MIN_YEAR) && (month >= 1U) && (month <= 12U) &&
           (day >= 1U) && (day <= 31U) && (hour <= 23U) && (minute <= 59U) && (second <= 59U);
}

static bool prv_parse_dated(const char *s_name, LogFileEntry_t *p_entry)
{
    uint32_t date = 0U;
    uint32_t time = 0U;
    if (!prv_read_digits(s_name, 8U, &date) || (s_name[8] != '_') ||
        !prv_read_digits(&s_name[9], 6U, &time)) {
        return false;
    }
    const uint32_t year = date / 10000U;
    const uint32_t month = (date / 100U) % 100U;
    const uint32_t day = date % 100U;
    const uint32_t hour = time / 10000U;
    const uint32_t minute = (time / 100U) % 100U;
    const uint32_t second = time % 100U;
    if (!prv_is_valid_time(year, month, day, hour, minute, second)) {
        return false;
    }

    const char *s_rest = &s_name[DATED_NAME_LEN];
    uint16_t ui16_index = 0U;
    if (s_rest[0] == '_') {
        if (!prv_read_index(&s_rest[1], &ui16_index)) {
            return false;
        }
    } else if (!prv_is_bin_extension(s_rest)) {
        return false;
    }

    p_entry->b_has_time = true;
    p_entry->ui16_year = (uint16_t)year;
    p_entry->ui8_month = (uint8_t)month;
    p_entry->ui8_day = (uint8_t)day;
    p_entry->ui8_hour = (uint8_t)hour;
    p_entry->ui8_minute = (uint8_t)minute;
    p_entry->ui8_second = (uint8_t)second;
    p_entry->ui16_index = ui16_index;
    return true;
}

/* Newest first: any dated file > any session file; then by time / number. */
static uint64_t prv_sort_key(const LogFileEntry_t *p_entry)
{
    if (!p_entry->b_has_time) {
        return (uint64_t)p_entry->ui16_index;
    }
    uint64_t key = p_entry->ui16_year;
    key = (key * 100U) + p_entry->ui8_month;
    key = (key * 100U) + p_entry->ui8_day;
    key = (key * 100U) + p_entry->ui8_hour;
    key = (key * 100U) + p_entry->ui8_minute;
    key = (key * 100U) + p_entry->ui8_second;
    return (key * (MAX_INDEX + 1U)) + p_entry->ui16_index + (MAX_INDEX + 1U);
}

/* Days since 1970-01-01 of a civil date (H. Hinnant's algorithm). */
static int32_t prv_days_from_civil(int32_t year, int32_t month, int32_t day)
{
    year -= (month <= 2) ? 1 : 0;
    const int32_t era = ((year >= 0) ? year : (year - 399)) / 400;
    const int32_t yoe = year - (era * 400);
    const int32_t doy = (((153 * (month + ((month > 2) ? -3 : 9))) + 2) / 5) + day - 1;
    const int32_t doe = (yoe * 365) + (yoe / 4) - (yoe / 100) + doy;
    return (era * 146097) + doe - 719468;
}

static int64_t prv_seconds(int32_t year, int32_t month, int32_t day,
                           int32_t hour, int32_t minute, int32_t second)
{
    return ((int64_t)prv_days_from_civil(year, month, day) * SECONDS_PER_DAY) +
           (int64_t)((hour * 3600) + (minute * 60) + second);
}

static void prv_shift_down(LogFileList_t *p_list, uint8_t ui8_from)
{
    const uint8_t ui8_last = (p_list->ui8_count < LOG_FILE_LIST_MAX) ? p_list->ui8_count
                                                                     : (uint8_t)(LOG_FILE_LIST_MAX - 1U);
    for (uint8_t i = ui8_last; i > ui8_from; i--) {
        p_list->entries[i] = p_list->entries[i - 1U];
    }
    if (p_list->ui8_count < LOG_FILE_LIST_MAX) {
        p_list->ui8_count++;
    }
}

static void prv_count_file(LogFileList_t *p_list)
{
    if (p_list->ui16_total_files < UINT16_MAX) {
        p_list->ui16_total_files++;
    }
}

/* =========================================================================
 * PUBLIC API
 * ========================================================================= */

void vd_LogFileList_Clear(LogFileList_t *p_list)
{
    if (p_list != NULL) {
        (void)memset(p_list, 0, sizeof(*p_list));
    }
}

bool b_LogFileList_ParseName(const char *s_name, LogFileEntry_t *p_entry)
{
    if ((s_name == NULL) || (p_entry == NULL)) {
        return false;
    }
    (void)memset(p_entry, 0, sizeof(*p_entry));
    const size_t len = strlen(s_name);
    if (len < (SESSION_PREFIX_LEN + 1U + EXT_LEN)) {
        return false;
    }
    if (strncmp(s_name, SESSION_PREFIX, SESSION_PREFIX_LEN) == 0) {
        return prv_read_index(&s_name[SESSION_PREFIX_LEN], &p_entry->ui16_index);
    }
    if ((len >= (DATED_NAME_LEN + EXT_LEN)) && prv_parse_dated(s_name, p_entry)) {
        return true;
    }
    (void)memset(p_entry, 0, sizeof(*p_entry));
    return false;
}

void vd_LogFileList_InsertSorted(LogFileList_t *p_list, const LogFileEntry_t *p_entry)
{
    if ((p_list == NULL) || (p_entry == NULL)) {
        return;
    }
    prv_count_file(p_list);
    const uint64_t key = prv_sort_key(p_entry);
    uint8_t ui8_pos = 0U;
    while ((ui8_pos < p_list->ui8_count) && (prv_sort_key(&p_list->entries[ui8_pos]) >= key)) {
        ui8_pos++;
    }
    if (ui8_pos >= LOG_FILE_LIST_MAX) {
        return;   /* older than every kept file */
    }
    prv_shift_down(p_list, ui8_pos);
    p_list->entries[ui8_pos] = *p_entry;
}

void vd_LogFileList_PushNewest(LogFileList_t *p_list, const LogFileEntry_t *p_entry)
{
    if ((p_list == NULL) || (p_entry == NULL)) {
        return;
    }
    prv_count_file(p_list);
    prv_shift_down(p_list, 0U);
    p_list->entries[0] = *p_entry;
}

void vd_LogFileList_SetDurationFromFat(LogFileEntry_t *p_entry, uint16_t ui16_fat_date, uint16_t ui16_fat_time)
{
    if (p_entry == NULL) {
        return;
    }
    const uint32_t year = 1980U + ((uint32_t)ui16_fat_date >> 9);
    const uint32_t month = ((uint32_t)ui16_fat_date >> 5) & 0x0FU;
    const uint32_t day = (uint32_t)ui16_fat_date & 0x1FU;
    const uint32_t hour = (uint32_t)ui16_fat_time >> 11;
    const uint32_t minute = ((uint32_t)ui16_fat_time >> 5) & 0x3FU;
    const uint32_t second = ((uint32_t)ui16_fat_time & 0x1FU) * 2U;

    if (p_entry->b_has_time && prv_is_valid_time(year, month, day, hour, minute, second)) {
        const int64_t end = prv_seconds((int32_t)year, (int32_t)month, (int32_t)day,
                                        (int32_t)hour, (int32_t)minute, (int32_t)second);
        const int64_t start = prv_seconds(p_entry->ui16_year, p_entry->ui8_month, p_entry->ui8_day,
                                          p_entry->ui8_hour, p_entry->ui8_minute, p_entry->ui8_second);
        const int64_t diff = end - start;
        /* -1: FAT keeps even seconds, a file closed within 1 s of an odd start */
        if ((diff >= -1) && (diff <= (int64_t)LOG_FILE_MAX_EXACT_S)) {
            p_entry->ui32_duration_s = (diff > 0) ? (uint32_t)diff : 0U;
            p_entry->e_duration = (uint8_t)LOG_FILE_DURATION_EXACT;
            return;
        }
    }
    if (p_entry->ui32_size_B > 0U) {
        p_entry->ui32_duration_s = p_entry->ui32_size_B / LOG_FILE_EST_RATE_B_PER_S;
        p_entry->e_duration = (uint8_t)LOG_FILE_DURATION_ESTIMATED;
    } else {
        p_entry->ui32_duration_s = 0U;
        p_entry->e_duration = (uint8_t)LOG_FILE_DURATION_NONE;
    }
}

uint32_t ui32_LogFileList_FatTime(uint16_t ui16_year, uint8_t ui8_month, uint8_t ui8_day,
                                  uint8_t ui8_hour, uint8_t ui8_minute, uint8_t ui8_second)
{
    if (!prv_is_valid_time(ui16_year, ui8_month, ui8_day, ui8_hour, ui8_minute, ui8_second) ||
        (ui16_year > (1980U + 127U))) {
        return 0U;
    }
    return ((uint32_t)(ui16_year - 1980U) << 25) | ((uint32_t)ui8_month << 21) |
           ((uint32_t)ui8_day << 16) | ((uint32_t)ui8_hour << 11) |
           ((uint32_t)ui8_minute << 5) | ((uint32_t)ui8_second / 2U);
}
