/**
 * @file    AMS_gps_algorithms.h
 * @brief   Domain-layer algorithms for turning parsed NMEA frames into a
 *          GPS_Data_t snapshot. Pure functions: given the current snapshot
 *          and a parsed frame, return the updated snapshot. No hardware,
 *          no FreeRTOS, no queue/DMA handling — that stays in
 *          AMS_GPS_Task.c, which calls these after minmea_parse_rmc()
 *          succeeds.
 *
 *          Extracted out of AMS_GPS_Task.c's task loop so this conversion
 *          logic can be unit-tested directly (a `for(;;)` task loop that
 *          blocks on a queue can't be called from a host test).
 *
 *          Only $xxRMC is handled: the NEO-M9N is configured to emit RMC
 *          alone at 10-20 Hz. Anything else ($GNTXT at boot, stray GGA/GSV
 *          if the receiver config gets reset) is dropped — first in the ISR
 *          by b_GPS_BurstContainsRmc(), then in the task's switch default.
 */
#ifndef ALGORITHMS_GPS_ALGORITHMS_H_
#define ALGORITHMS_GPS_ALGORITHMS_H_

#include <stdint.h>
#include <stdbool.h>
#include "AMS_DataTypes.h"
#include "Middleware/minmea.h"

/**
 * @brief  Applies a parsed $xxRMC frame to a GPS_Data_t snapshot.
 *
 *         - status 'V' (frame.valid == false): b_fix_valid is cleared, speed is
 *           set to 0, ui32_lost_fix_count is incremented if transitioning from
 *           valid, and ui32_no_fix_duration_ms & ui32_current_no_fix_ms accumulate
 *           elapsed time. Position, course, time, date and ui32_last_fix_tick_ms
 *           are left untouched — never overwrite a good fix position with data
 *           the receiver flags as invalid.
 *         - status 'A' (frame.valid == true): b_fix_valid is set,
 *           ui32_current_no_fix_ms is reset to 0, and every field is converted
 *           from minmea fixed-point to the GPS_Data_t units (µdeg, km/h ×1000,
 *           0.01°, ms). If recovering from loss of fix, the final elapsed delta
 *           is added to ui32_no_fix_duration_ms. A field minmea reports as empty
 *           (scale == 0 / -1) keeps its previous value.
 *
 * @param  current      The GPS_Data_t snapshot before this frame.
 * @param  p_frame      Parsed RMC frame (from minmea_parse_rmc()).
 * @param  ui32_now_ms  Current system tick — caller reads this
 *                       (osKernelGetTickCount() in the real task, same tick
 *                       base the Broker uses for freshness — see
 *                       docs/architecture/Data_Broker.md), passed in so this
 *                       function has no hardware dependency of its own.
 * @retval Updated GPS_Data_t snapshot.
 */
GPS_Data_t GPS_ApplyRmcFrame(GPS_Data_t current,
                                const struct minmea_sentence_rmc *p_frame,
                                uint32_t ui32_now_ms);

/**
 * @brief  Applies a timeout / disconnection to a GPS_Data_t snapshot.
 *         Clears b_fix_valid and speed to 0, increments ui32_lost_fix_count
 *         if transitioning from valid, accumulates elapsed time into
 *         ui32_no_fix_duration_ms and ui32_current_no_fix_ms, while preserving
 *         the last known position, course, time/date and ui32_last_fix_tick_ms.
 * @param  current      The GPS_Data_t snapshot before the timeout.
 * @param  ui32_now_ms  Current system tick.
 * @retval Updated GPS_Data_t snapshot.
 */
GPS_Data_t GPS_ApplyTimeout(GPS_Data_t current, uint32_t ui32_now_ms);

/**
 * @brief  ISR-safe pre-filter: does a raw UART burst contain at least one
 *         "$xxRMC" sentence start (any 2-char talker: GP, GN, GL, GA, GB...)?
 *
 *         Meant to run inside HAL_UARTEx_RxEventCallback() before queueing,
 *         so bursts made only of $GNTXT / other sentences never reach the
 *         queue. Linear scan, no allocation, no library calls. It only looks
 *         at the header — checksum and field validation stay in the task
 *         (minmea_parse_rmc()).
 *
 * @param  p_buf       Raw received bytes (not necessarily NUL-terminated).
 * @param  ui16_len    Number of valid bytes in p_buf.
 * @retval true if a "$??RMC" header is found, false otherwise (or NULL buf).
 */
bool b_GPS_BurstContainsRmc(const uint8_t *p_buf, uint16_t ui16_len);

/**
 * @brief  Splits a NUL-terminated burst into NMEA sentences, one per call.
 *
 *         Finds the next '$', ends that sentence at its '\n' (overwritten
 *         with '\0', IN PLACE) and moves the cursor past it. Bytes before
 *         the '$' are skipped. A last sentence without '\n' is returned as
 *         is, and the cursor is set to NULL (burst finished). A trailing
 *         '\r' is left in the sentence (minmea accepts it).
 *
 *         Usage:
 *           char *cursor = burst;
 *           char *line;
 *           while ((line = p_GPS_NextSentence(&cursor)) != NULL) { ... }
 *
 * @param  pp_cursor  In: where to start. Out: where the next call starts
 *                    (NULL when the burst is finished).
 * @retval Start of the sentence ('$'), or NULL if there is none left (also
 *         for a NULL cursor).
 */
char *p_GPS_NextSentence(char **pp_cursor);

#endif /* ALGORITHMS_GPS_ALGORITHMS_H_ */
