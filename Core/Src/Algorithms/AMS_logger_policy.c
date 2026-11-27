/**
 * @file    AMS_logger_policy.c
 * @brief   SD logger decisions. See AMS_logger_policy.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_logger_policy.h"

LoggerAction_t e_LogPolicy_RecordAction(bool b_requested, bool b_recording)
{
    if (b_requested && !b_recording) {
        return LOGGER_ACTION_START;
    }
    if (!b_requested && b_recording) {
        return LOGGER_ACTION_STOP;
    }
    return LOGGER_ACTION_NONE;
}

bool b_LogPolicy_LatencySealDue(uint32_t ui32_now_ms, uint32_t ui32_last_flush_ms,
                                uint32_t ui32_max_latency_ms)
{
    return (ui32_now_ms - ui32_last_flush_ms) >= ui32_max_latency_ms;
}

bool b_LogPolicy_SyncDue(uint8_t ui8_blocks_unsynced, uint8_t ui8_every_n_blocks,
                         uint32_t ui32_now_ms, uint32_t ui32_last_sync_ms,
                         uint32_t ui32_period_ms)
{
    if (ui8_blocks_unsynced == 0U) {
        return false;
    }
    return (ui8_blocks_unsynced >= ui8_every_n_blocks) ||
           ((ui32_now_ms - ui32_last_sync_ms) >= ui32_period_ms);
}

uint16_t ui16_LogPolicy_MaxMs(uint16_t ui16_max_ms, uint32_t ui32_elapsed_ms)
{
    if (ui32_elapsed_ms <= ui16_max_ms) {
        return ui16_max_ms;
    }
    return (ui32_elapsed_ms > UINT16_MAX) ? (uint16_t)UINT16_MAX : (uint16_t)ui32_elapsed_ms;
}
