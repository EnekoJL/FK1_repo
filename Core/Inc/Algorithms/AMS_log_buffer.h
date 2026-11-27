/**
 * @file    AMS_log_buffer.h
 * @brief   Multi-block (ping-pong generalised to N) buffer pool for the SD
 *          event log.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency, so it is
 *          host-testable. It is NOT thread-safe by itself: the caller
 *          (Middleware/AMS_Logger_Task.c) wraps every call in a critical section.
 *
 *          Block lifecycle:  free (zeroed) -> active (producers append) ->
 *          sealed (waiting for / being written to SD) -> zeroed by the
 *          writer -> released back to free.
 *
 *          Invariants:
 *            - Sealed blocks are ui8_flush_idx .. ui8_flush_idx+ui8_full_count-1.
 *            - Active block index = (ui8_flush_idx + ui8_full_count) % LOG_NUM_BLOCKS,
 *              so producers can never write into a sealed block.
 *            - A block stays sealed while the writer's f_write runs on it: no
 *              copy and no lock held during SD I/O.
 *            - Free blocks are all-zero, so sealing is O(1) (the tail is already
 *              LOG_SRC_PAD) and never memsets inside the critical section.
 */
#ifndef ALGORITHMS_LOG_BUFFER_H_
#define ALGORITHMS_LOG_BUFFER_H_

#include <stdint.h>
#include <stdbool.h>
#include "Algorithms/AMS_log_format.h"

/** Pool depth. 2 = classic ping-pong. SD stall tolerance = (N-1) * block fill time. */
#define LOG_NUM_BLOCKS  4U

_Static_assert(LOG_NUM_BLOCKS >= 2U, "Need at least ping-pong");
_Static_assert(LOG_NUM_BLOCKS <= UINT8_MAX, "Block indices are 8-bit");

typedef enum {
    LOG_APPEND_OK = 0,
    LOG_APPEND_OK_BLOCK_READY,  /**< Stored AND a block was sealed -> wake the writer */
    LOG_APPEND_DROPPED,         /**< Every spare block is sealed (SD stall): record discarded */
    LOG_APPEND_INVALID,         /**< Bad arguments: nothing stored, seq not consumed */
} LogAppendResult_t;

typedef struct {
    /* First member on purpose: with the pool instance aligned(4), every block
     * starts 4-byte aligned, as the SDIO DMA (word memory alignment) needs. */
    uint8_t  aui8_block[LOG_NUM_BLOCKS][LOG_BLOCK_SIZE_B];
    uint16_t ui16_fill_B;           /**< Bytes used in the active block */
    uint16_t ui16_seq;              /**< Next record sequence number */
    uint8_t  ui8_flush_idx;         /**< Oldest sealed block = next one to go to SD */
    uint8_t  ui8_full_count;        /**< Sealed blocks, incl. the one being written */
    uint8_t  ui8_full_count_max;    /**< High-water mark of ui8_full_count */
    uint32_t ui32_dropped_records;  /**< Records discarded because no block was free */
} LogBufferPool_t;

/**
 * @brief Zeroes the whole pool (all blocks free and zeroed, counters reset).
 */
void vd_LogBuf_Init(LogBufferPool_t *p_pool);

/**
 * @brief Appends one record to the active block, sealing it first if the
 *        record doesn't fit. A block that becomes exactly full is sealed
 *        immediately.
 *
 * @param  p_pool             Pool to append to.
 * @param  ui32_timestamp_ms  Timestamp stored in the record header.
 * @param  ui8_source_id      LogSourceId_t, must not be LOG_SRC_PAD.
 * @param  p_payload          Payload bytes (may be NULL only if ui8_len == 0).
 * @param  ui8_len            Payload length, <= LOG_MAX_PAYLOAD_B.
 * @retval LOG_APPEND_OK / LOG_APPEND_OK_BLOCK_READY  record stored.
 * @retval LOG_APPEND_DROPPED  no free block; sequence number still consumed.
 * @retval LOG_APPEND_INVALID  bad arguments.
 */
LogAppendResult_t e_LogBuf_Append(LogBufferPool_t *p_pool, uint32_t ui32_timestamp_ms,
                                  uint8_t ui8_source_id, const void *p_payload, uint8_t ui8_len);

/**
 * @brief Seals the active block even though it is only partly filled (the
 *        latency bound for low data rates).
 * @retval true   a non-empty block was sealed.
 * @retval false  active block empty, no free block to move to, or NULL pool.
 */
bool b_LogBuf_Seal(LogBufferPool_t *p_pool);

/**
 * @brief Oldest sealed block, or NULL if none. Does not release it.
 */
uint8_t *p_LogBuf_PeekSealed(LogBufferPool_t *p_pool);

/**
 * @brief Returns the oldest sealed block to the free set. The caller must
 *        have zeroed it first (see the invariants above).
 */
void vd_LogBuf_Release(LogBufferPool_t *p_pool);

#endif /* ALGORITHMS_LOG_BUFFER_H_ */
