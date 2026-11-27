/**
 * @file    AMS_log_buffer.c
 * @brief   Multi-block buffer pool for the SD event log. See AMS_log_buffer.h.
 */
#include "Algorithms/AMS_log_buffer.h"
#include <stddef.h>
#include <string.h>

static uint8_t prv_active_idx(const LogBufferPool_t *p_pool)
{
    return (uint8_t)((p_pool->ui8_flush_idx + p_pool->ui8_full_count) % LOG_NUM_BLOCKS);
}

/* O(1): the tail of the active block is already zero because the writer
 * clears every block before releasing it. */
static bool prv_seal_active(LogBufferPool_t *p_pool)
{
    if (p_pool->ui8_full_count >= (LOG_NUM_BLOCKS - 1U)) {
        return false; /* The active block is the only non-sealed one */
    }
    p_pool->ui8_full_count++;
    if (p_pool->ui8_full_count > p_pool->ui8_full_count_max) {
        p_pool->ui8_full_count_max = p_pool->ui8_full_count;
    }
    p_pool->ui16_fill_B = 0U;
    return true;
}

void vd_LogBuf_Init(LogBufferPool_t *p_pool)
{
    if (p_pool != NULL) {
        memset(p_pool, 0, sizeof(*p_pool));
    }
}

LogAppendResult_t e_LogBuf_Append(LogBufferPool_t *p_pool, uint32_t ui32_timestamp_ms,
                                  uint8_t ui8_source_id, const void *p_payload, uint8_t ui8_len)
{
    if ((p_pool == NULL) || (ui8_len > LOG_MAX_PAYLOAD_B) ||
        ((ui8_len > 0U) && (p_payload == NULL)) || (ui8_source_id == (uint8_t)LOG_SRC_PAD)) {
        return LOG_APPEND_INVALID;
    }

    const uint16_t ui16_record_B = (uint16_t)(sizeof(LogRecordHeader_t) + ui8_len);
    const uint16_t ui16_seq      = p_pool->ui16_seq++;  /* Consumed even on drop: gaps = loss */
    bool b_sealed = false;

    if (((uint32_t)p_pool->ui16_fill_B + ui16_record_B) > LOG_BLOCK_SIZE_B) {
        if (!prv_seal_active(p_pool)) {
            p_pool->ui32_dropped_records++;
            return LOG_APPEND_DROPPED;
        }
        b_sealed = true;
    }

    uint8_t *p_dst = &p_pool->aui8_block[prv_active_idx(p_pool)][p_pool->ui16_fill_B];
    const LogRecordHeader_t header = {
        .ui32_timestamp_ms = ui32_timestamp_ms,
        .ui16_seq          = ui16_seq,
        .ui8_source_id     = ui8_source_id,
        .ui8_payload_len   = ui8_len,
    };
    memcpy(p_dst, &header, sizeof(header));
    if (ui8_len > 0U) {
        memcpy(p_dst + sizeof(header), p_payload, ui8_len);
    }
    p_pool->ui16_fill_B = (uint16_t)(p_pool->ui16_fill_B + ui16_record_B);

    /* Exactly full: seal now instead of waiting for the next record to notice */
    if ((p_pool->ui16_fill_B == LOG_BLOCK_SIZE_B) && prv_seal_active(p_pool)) {
        b_sealed = true;
    }
    return b_sealed ? LOG_APPEND_OK_BLOCK_READY : LOG_APPEND_OK;
}

bool b_LogBuf_Seal(LogBufferPool_t *p_pool)
{
    if ((p_pool == NULL) || (p_pool->ui16_fill_B == 0U)) {
        return false;
    }
    return prv_seal_active(p_pool);
}

uint8_t *p_LogBuf_PeekSealed(LogBufferPool_t *p_pool)
{
    if ((p_pool == NULL) || (p_pool->ui8_full_count == 0U)) {
        return NULL;
    }
    return p_pool->aui8_block[p_pool->ui8_flush_idx];
}

void vd_LogBuf_Release(LogBufferPool_t *p_pool)
{
    if ((p_pool == NULL) || (p_pool->ui8_full_count == 0U)) {
        return;
    }
    p_pool->ui8_flush_idx = (uint8_t)((p_pool->ui8_flush_idx + 1U) % LOG_NUM_BLOCKS);
    p_pool->ui8_full_count--;
}
