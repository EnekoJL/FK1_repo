/**
 * @file    AMS_gps_algorithms.c
 * @brief   See AMS_gps_algorithms.h.
 */

#include "Algorithms/AMS_gps_algorithms.h"
#include <string.h>
#include <stddef.h>

/* "$" + 2-char talker + "RMC" */
#define GPS_RMC_HEADER_LEN  6u

/**
 * @brief Converts an NMEA (D)DDMM.MMMM coordinate from minmea fixed-point to
 *        signed micro-degrees using integer arithmetic only.
 *        minmea already applies the N/S, E/W sign to value, and C's / and %
 *        both truncate toward zero, so degrees and minutes share that sign.
 */
static int32_t prv_coord_to_udeg(const struct minmea_float *p_coord)
{
    int32_t degrees = p_coord->value / (p_coord->scale * 100);
    int32_t minutes = p_coord->value % (p_coord->scale * 100);

    return degrees * 1000000 +
        (int32_t)(((int64_t)minutes * 1000000) / (60 * p_coord->scale));
}

GPS_Data_t GPS_ApplyRmcFrame(GPS_Data_t current,
                                const struct minmea_sentence_rmc *p_frame,
                                uint32_t ui32_now_ms)
{
    GPS_Data_t out = current;

    uint32_t ui32_dt_ms = 0u;
    if (current.ui32_last_tick_ms > 0u && ui32_now_ms >= current.ui32_last_tick_ms) {
        ui32_dt_ms = ui32_now_ms - current.ui32_last_tick_ms;
    }

    /* Status 'V': flag invalid, clear speed to 0, keep position from last good fix */
    if (!p_frame->valid) {
        if (current.b_fix_valid) {
            out.ui32_lost_fix_count = current.ui32_lost_fix_count + 1u;
        }
        out.b_fix_valid             = false;
        out.i32_vel_kmh_x1000       = 0;
        out.ui32_no_fix_duration_ms = current.ui32_no_fix_duration_ms + ui32_dt_ms;
        out.ui32_current_no_fix_ms  = current.ui32_current_no_fix_ms + ui32_dt_ms;
        out.ui32_last_tick_ms       = ui32_now_ms;
        return out;
    }

    /* Status 'A': if recovering from loss-of-fix, accumulate the final delta up to now */
    if (!current.b_fix_valid) {
        out.ui32_no_fix_duration_ms = current.ui32_no_fix_duration_ms + ui32_dt_ms;
    }

    out.b_fix_valid            = true;
    out.ui32_current_no_fix_ms = 0u;

    if (p_frame->latitude.scale != 0) {
        out.i32_latitude_udeg = prv_coord_to_udeg(&p_frame->latitude);
    }
    if (p_frame->longitude.scale != 0) {
        out.i32_longitude_udeg = prv_coord_to_udeg(&p_frame->longitude);
    }

    /* Speed: knots -> km/h (1 kn = 1.852 km/h), integer x1000 */
    int32_t i32_knots_x1000 = minmea_rescale(&p_frame->speed, 1000);
    out.i32_vel_kmh_x1000   = (i32_knots_x1000 * 1852) / 1000;

    /* Course over ground in 0.01 deg. Empty field (scale 0) keeps the last
     * value; rounding 359.996 up gives 36000, which wraps to 0. */
    if (p_frame->course.scale != 0) {
        int32_t i32_course_cdeg = minmea_rescale(&p_frame->course, 100) % 36000;
        if (i32_course_cdeg < 0) {
            i32_course_cdeg += 36000;
        }
        out.ui16_course_cdeg = (uint16_t)i32_course_cdeg;
    }

    /* UTC time (minmea sets -1 when the field is empty) */
    if (p_frame->time.hours >= 0) {
        out.ui8_hour         = (uint8_t)p_frame->time.hours;
        out.ui8_minute       = (uint8_t)p_frame->time.minutes;
        out.ui8_second       = (uint8_t)p_frame->time.seconds;
        out.ui16_millisecond = (uint16_t)(p_frame->time.microseconds / 1000);
    }

    /* UTC date — RMC carries a 2-digit year (ddmmyy) */
    if (p_frame->date.year >= 0) {
        out.ui8_day   = (uint8_t)p_frame->date.day;
        out.ui8_month = (uint8_t)p_frame->date.month;
        out.ui16_year = (uint16_t)(2000 + p_frame->date.year);
    }

    out.ui32_last_fix_tick_ms = ui32_now_ms;
    out.ui32_last_tick_ms     = ui32_now_ms;

    return out;
}

GPS_Data_t GPS_ApplyTimeout(GPS_Data_t current, uint32_t ui32_now_ms)
{
    GPS_Data_t out = current;

    uint32_t ui32_dt_ms = 0u;
    if (current.ui32_last_tick_ms > 0u && ui32_now_ms >= current.ui32_last_tick_ms) {
        ui32_dt_ms = ui32_now_ms - current.ui32_last_tick_ms;
    }

    if (current.b_fix_valid) {
        out.ui32_lost_fix_count = current.ui32_lost_fix_count + 1u;
    }

    out.b_fix_valid             = false;
    out.i32_vel_kmh_x1000       = 0;
    out.ui32_no_fix_duration_ms = current.ui32_no_fix_duration_ms + ui32_dt_ms;
    out.ui32_current_no_fix_ms  = current.ui32_current_no_fix_ms + ui32_dt_ms;
    out.ui32_last_tick_ms       = ui32_now_ms;

    /* Position, course, time/date and last_fix_tick_ms are preserved as the
     * last known state (Option A) */
    return out;
}

bool b_GPS_BurstContainsRmc(const uint8_t *p_buf, uint16_t ui16_len)
{
    if (p_buf == NULL || ui16_len < GPS_RMC_HEADER_LEN) {
        return false;
    }

    for (uint16_t i = 0u; i <= (uint16_t)(ui16_len - GPS_RMC_HEADER_LEN); i++) {
        if (p_buf[i]     == '$' &&
            p_buf[i + 3] == 'R' &&
            p_buf[i + 4] == 'M' &&
            p_buf[i + 5] == 'C') {
            return true;
        }
    }
    return false;
}

char *p_GPS_NextSentence(char **pp_cursor)
{
    if (pp_cursor == NULL || *pp_cursor == NULL) {
        return NULL;
    }

    char *p_start = strchr(*pp_cursor, '$');
    if (p_start == NULL) {
        *pp_cursor = NULL;
        return NULL;
    }

    char *p_end = strchr(p_start, '\n');
    if (p_end != NULL) {
        *p_end = '\0';
        *pp_cursor = p_end + 1;
    } else {
        *pp_cursor = NULL;
    }
    return p_start;
}
