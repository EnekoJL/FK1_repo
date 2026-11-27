/**
 * @file    AMS_logger_policy.h
 * @brief   SD logger decisions (start / stop, latency seal, f_sync, max time).
 *          Pure: no HAL, no FreeRTOS, no FatFs. AMS_Logger_Task.c calls these
 *          and does the I/O; every "when" of the logger lives here.
 *
 *          Times are tick counts in ms (osKernelGetTickCount()). Every
 *          elapsed time is (now - then) in uint32_t, so a tick wrap-around
 *          (~49.7 days) gives the right answer.
 */

#ifndef AMS_LOGGER_POLICY_H_
#define AMS_LOGGER_POLICY_H_

#include <stdbool.h>
#include <stdint.h>

/** What the logger thread must do with the recording state on this wake. */
typedef enum {
    LOGGER_ACTION_NONE  = 0,  /**< Requested state = actual state     */
    LOGGER_ACTION_START = 1,  /**< Requested on, not recording yet    */
    LOGGER_ACTION_STOP  = 2   /**< Requested off, still recording     */
} LoggerAction_t;

/**
 * @brief  Compares the requested recording state (vd_Logger_SetRecording)
 *         with the actual one. A start that failed (no card) stays pending:
 *         the next wake returns START again.
 */
LoggerAction_t e_LogPolicy_RecordAction(bool b_requested, bool b_recording);

/**
 * @brief  true when the partial active block must be sealed because nothing
 *         was written for at least ui32_max_latency_ms (low data rate: data
 *         must not sit in RAM).
 */
bool b_LogPolicy_LatencySealDue(uint32_t ui32_now_ms, uint32_t ui32_last_flush_ms,
                                uint32_t ui32_max_latency_ms);

/**
 * @brief  true when f_sync must run: at least one unsynced block and either
 *         ui8_every_n_blocks are waiting or ui32_period_ms passed since the
 *         last sync. Nothing unsynced = never.
 */
bool b_LogPolicy_SyncDue(uint8_t ui8_blocks_unsynced, uint8_t ui8_every_n_blocks,
                         uint32_t ui32_now_ms, uint32_t ui32_last_sync_ms,
                         uint32_t ui32_period_ms);

/**
 * @brief  Running maximum of a duration for the logger stats record:
 *         max(ui16_max_ms, ui32_elapsed_ms), saturated at UINT16_MAX.
 */
uint16_t ui16_LogPolicy_MaxMs(uint16_t ui16_max_ms, uint32_t ui32_elapsed_ms);

#endif /* AMS_LOGGER_POLICY_H_ */
