/**
 * @file    test_AMS_log_buffer.c
 * @brief   Unit tests for Algorithms/AMS_log_buffer.c — pure, no mocks needed
 *          (no hardware/RTOS dependency; the critical sections live in
 *          Middleware/AMS_Log_Task.c, not here).
 */

#include <string.h>
#include "unity.h"
#include "Algorithms/AMS_log_buffer.h"

TEST_SOURCE_FILE("Algorithms/AMS_log_buffer.c")

/* 8 B header + 120 B payload = 128 B -> exactly 32 records per 4096 B block */
#define REC_PAYLOAD_B     120U
#define REC_TOTAL_B       (sizeof(LogRecordHeader_t) + REC_PAYLOAD_B)
#define RECS_PER_BLOCK    (LOG_BLOCK_SIZE_B / REC_TOTAL_B)

/* Static, not a stack local: the pool is 16 KB */
static LogBufferPool_t s_pool;
static uint8_t aui8_payload[LOG_MAX_PAYLOAD_B];

void setUp(void)
{
    vd_LogBuf_Init(&s_pool);
    for (uint16_t i = 0U; i < sizeof(aui8_payload); i++) {
        aui8_payload[i] = (uint8_t)(i + 1U); /* never zero, so it can't look like padding */
    }
}

void tearDown(void) {}

/* Appends records until n blocks have been sealed. */
static void prv_fill_blocks(uint8_t ui8_n)
{
    for (uint32_t i = 0U; i < (uint32_t)ui8_n * RECS_PER_BLOCK; i++) {
        LogAppendResult_t e_res = e_LogBuf_Append(&s_pool, i, LOG_SRC_GPS_RMC, aui8_payload, REC_PAYLOAD_B);
        TEST_ASSERT_TRUE((e_res == LOG_APPEND_OK) || (e_res == LOG_APPEND_OK_BLOCK_READY));
    }
}

static LogRecordHeader_t prv_header_at(const uint8_t *p_block, uint16_t ui16_offset_B)
{
    LogRecordHeader_t header;
    memcpy(&header, &p_block[ui16_offset_B], sizeof(header));
    return header;
}

/* =========================================================================
 * Wire format: header fields and payload land byte-exact at offset 0.
 * ========================================================================= */

void test_Append_writes_header_and_payload_at_block_start(void)
{
    TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, 12345U, LOG_SRC_CAN_INVERTER, aui8_payload, 11U));

    LogRecordHeader_t header = prv_header_at(s_pool.aui8_block[0], 0U);
    TEST_ASSERT_EQUAL_UINT32(12345U, header.ui32_timestamp_ms);
    TEST_ASSERT_EQUAL_UINT16(0U, header.ui16_seq);
    TEST_ASSERT_EQUAL_UINT8(LOG_SRC_CAN_INVERTER, header.ui8_source_id);
    TEST_ASSERT_EQUAL_UINT8(11U, header.ui8_payload_len);
    TEST_ASSERT_EQUAL_MEMORY(aui8_payload, &s_pool.aui8_block[0][sizeof(LogRecordHeader_t)], 11U);
    TEST_ASSERT_EQUAL_UINT16(sizeof(LogRecordHeader_t) + 11U, s_pool.ui16_fill_B);
    TEST_ASSERT_NULL(p_LogBuf_PeekSealed(&s_pool)); /* nothing sealed yet */
}

void test_Append_records_are_back_to_back_with_increasing_seq(void)
{
    TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, 1U, LOG_SRC_SENSORS_ADC, aui8_payload, 6U));
    TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, 2U, LOG_SRC_GPS_RMC, aui8_payload, 18U));

    LogRecordHeader_t second = prv_header_at(s_pool.aui8_block[0], (uint16_t)(sizeof(LogRecordHeader_t) + 6U));
    TEST_ASSERT_EQUAL_UINT16(1U, second.ui16_seq);
    TEST_ASSERT_EQUAL_UINT8(LOG_SRC_GPS_RMC, second.ui8_source_id);
    TEST_ASSERT_EQUAL_UINT32(2U, second.ui32_timestamp_ms);
}

void test_Append_zero_length_payload_accepts_null_pointer(void)
{
    TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_LOGGER_STATS, NULL, 0U));
    TEST_ASSERT_EQUAL_UINT16(sizeof(LogRecordHeader_t), s_pool.ui16_fill_B);
}

/* =========================================================================
 * Invalid arguments: nothing stored, sequence number NOT consumed (a seq gap
 * must only ever mean "dropped for lack of space").
 * ========================================================================= */

void test_Append_rejects_invalid_arguments_without_consuming_seq(void)
{
    TEST_ASSERT_EQUAL(LOG_APPEND_INVALID, e_LogBuf_Append(NULL, 0U, LOG_SRC_GPS_RMC, aui8_payload, 4U));
    TEST_ASSERT_EQUAL(LOG_APPEND_INVALID, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_PAD, aui8_payload, 4U));
    TEST_ASSERT_EQUAL(LOG_APPEND_INVALID, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_GPS_RMC, NULL, 4U));
    TEST_ASSERT_EQUAL(LOG_APPEND_INVALID,
                      e_LogBuf_Append(&s_pool, 0U, LOG_SRC_GPS_RMC, aui8_payload, (uint8_t)(LOG_MAX_PAYLOAD_B + 1U)));

    TEST_ASSERT_EQUAL_UINT16(0U, s_pool.ui16_fill_B);
    TEST_ASSERT_EQUAL_UINT16(0U, s_pool.ui16_seq);
}

/* =========================================================================
 * Sealing: exactly-full seals immediately; overflow seals and moves on with
 * a zero (= LOG_SRC_PAD) tail left in the sealed block.
 * ========================================================================= */

void test_Append_exactly_full_block_is_sealed_immediately(void)
{
    for (uint32_t i = 0U; i < (RECS_PER_BLOCK - 1U); i++) {
        TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, i, LOG_SRC_GPS_RMC, aui8_payload, REC_PAYLOAD_B));
    }
    TEST_ASSERT_EQUAL(LOG_APPEND_OK_BLOCK_READY,
                      e_LogBuf_Append(&s_pool, 99U, LOG_SRC_GPS_RMC, aui8_payload, REC_PAYLOAD_B));

    TEST_ASSERT_EQUAL_PTR(s_pool.aui8_block[0], p_LogBuf_PeekSealed(&s_pool));
    TEST_ASSERT_EQUAL_UINT16(0U, s_pool.ui16_fill_B);
}

void test_Append_overflow_seals_block_and_leaves_zero_padding(void)
{
    /* 8 + 200 = 208 B records: 19 fit (3952 B), 144 B tail is too small for the 20th */
    for (uint8_t i = 0U; i < 19U; i++) {
        TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, i, LOG_SRC_BMS_SPI, aui8_payload, LOG_MAX_PAYLOAD_B));
    }
    TEST_ASSERT_EQUAL(LOG_APPEND_OK_BLOCK_READY,
                      e_LogBuf_Append(&s_pool, 19U, LOG_SRC_BMS_SPI, aui8_payload, LOG_MAX_PAYLOAD_B));

    /* 20th record went to the start of block 1 */
    TEST_ASSERT_EQUAL_UINT8(LOG_SRC_BMS_SPI, prv_header_at(s_pool.aui8_block[1], 0U).ui8_source_id);
    TEST_ASSERT_EQUAL_UINT16(19U, prv_header_at(s_pool.aui8_block[1], 0U).ui16_seq);

    /* Block 0's tail is all zero: the decoder reads source_id 0 = PAD and skips */
    for (uint16_t i = 19U * 208U; i < LOG_BLOCK_SIZE_B; i++) {
        TEST_ASSERT_EQUAL_UINT8(0U, s_pool.aui8_block[0][i]);
    }
}

void test_Seal_partial_block_and_refuses_empty_one(void)
{
    TEST_ASSERT_FALSE(b_LogBuf_Seal(&s_pool)); /* empty active block */
    TEST_ASSERT_FALSE(b_LogBuf_Seal(NULL));

    TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_SENSORS_ADC, aui8_payload, 6U));
    TEST_ASSERT_TRUE(b_LogBuf_Seal(&s_pool));

    TEST_ASSERT_EQUAL_PTR(s_pool.aui8_block[0], p_LogBuf_PeekSealed(&s_pool));
    TEST_ASSERT_EQUAL_UINT16(0U, s_pool.ui16_fill_B);
    TEST_ASSERT_FALSE(b_LogBuf_Seal(&s_pool)); /* new active block is empty again */
}

/* =========================================================================
 * Backpressure: with N-1 blocks sealed (SD stalled), the active block fills
 * and then records are DROPPED — newest discarded, sealed data untouched,
 * and the seq gap makes the loss visible in the file.
 * ========================================================================= */

void test_Append_drops_when_all_spare_blocks_are_sealed(void)
{
    prv_fill_blocks((uint8_t)(LOG_NUM_BLOCKS - 1U));
    TEST_ASSERT_EQUAL_UINT8(LOG_NUM_BLOCKS - 1U, s_pool.ui8_full_count);

    /* Active block (the last one) fills up, but cannot be sealed: no free block */
    for (uint32_t i = 0U; i < RECS_PER_BLOCK; i++) {
        TEST_ASSERT_EQUAL(LOG_APPEND_OK, e_LogBuf_Append(&s_pool, i, LOG_SRC_GPS_RMC, aui8_payload, REC_PAYLOAD_B));
    }
    TEST_ASSERT_EQUAL_UINT16(LOG_BLOCK_SIZE_B, s_pool.ui16_fill_B);

    const uint16_t ui16_seq_before = s_pool.ui16_seq;
    TEST_ASSERT_EQUAL(LOG_APPEND_DROPPED, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_GPS_RMC, aui8_payload, 4U));
    TEST_ASSERT_EQUAL(LOG_APPEND_DROPPED, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_GPS_RMC, aui8_payload, 4U));

    TEST_ASSERT_EQUAL_UINT32(2U, s_pool.ui32_dropped_records);
    TEST_ASSERT_EQUAL_UINT16(ui16_seq_before + 2U, s_pool.ui16_seq);
    TEST_ASSERT_EQUAL_UINT8(LOG_NUM_BLOCKS - 1U, s_pool.ui8_full_count_max);
    TEST_ASSERT_FALSE(b_LogBuf_Seal(&s_pool)); /* force-seal also refuses */
}

void test_Release_frees_a_block_and_logging_resumes_after_stall(void)
{
    prv_fill_blocks((uint8_t)(LOG_NUM_BLOCKS - 1U));
    for (uint32_t i = 0U; i < RECS_PER_BLOCK; i++) {
        (void)e_LogBuf_Append(&s_pool, i, LOG_SRC_GPS_RMC, aui8_payload, REC_PAYLOAD_B);
    }
    TEST_ASSERT_EQUAL(LOG_APPEND_DROPPED, e_LogBuf_Append(&s_pool, 0U, LOG_SRC_GPS_RMC, aui8_payload, 4U));

    /* Writer finishes block 0: zero it, release it */
    uint8_t *p_block = p_LogBuf_PeekSealed(&s_pool);
    TEST_ASSERT_EQUAL_PTR(s_pool.aui8_block[0], p_block);
    memset(p_block, 0, LOG_BLOCK_SIZE_B);
    vd_LogBuf_Release(&s_pool);

    /* Next append seals the full active block and lands in the freed block 0 */
    TEST_ASSERT_EQUAL(LOG_APPEND_OK_BLOCK_READY, e_LogBuf_Append(&s_pool, 7U, LOG_SRC_GPS_RMC, aui8_payload, 4U));
    TEST_ASSERT_EQUAL_UINT32(7U, prv_header_at(s_pool.aui8_block[0], 0U).ui32_timestamp_ms);
    TEST_ASSERT_EQUAL_PTR(s_pool.aui8_block[1], p_LogBuf_PeekSealed(&s_pool));
}

/* =========================================================================
 * Ring wrap-around: flush order stays FIFO across many laps.
 * ========================================================================= */

void test_Peek_and_release_are_fifo_across_wraparound(void)
{
    for (uint8_t ui8_lap = 0U; ui8_lap < (3U * LOG_NUM_BLOCKS); ui8_lap++) {
        prv_fill_blocks(1U);

        uint8_t *p_block = p_LogBuf_PeekSealed(&s_pool);
        TEST_ASSERT_EQUAL_PTR(s_pool.aui8_block[ui8_lap % LOG_NUM_BLOCKS], p_block);
        memset(p_block, 0, LOG_BLOCK_SIZE_B);
        vd_LogBuf_Release(&s_pool);
        TEST_ASSERT_NULL(p_LogBuf_PeekSealed(&s_pool));
    }
    TEST_ASSERT_EQUAL_UINT32(0U, s_pool.ui32_dropped_records);
    TEST_ASSERT_EQUAL_UINT8(1U, s_pool.ui8_full_count_max);
}

void test_Release_on_empty_pool_is_a_no_op(void)
{
    vd_LogBuf_Release(&s_pool);
    vd_LogBuf_Release(NULL);
    TEST_ASSERT_EQUAL_UINT8(0U, s_pool.ui8_full_count);
    TEST_ASSERT_EQUAL_UINT8(0U, s_pool.ui8_flush_idx);
}

/* =========================================================================
 * DMA constraint: every block starts 4-byte aligned relative to the pool.
 * (Absolute alignment comes from aligned(4) on the pool instance.)
 * ========================================================================= */

void test_Blocks_are_word_aligned_relative_to_pool(void)
{
    for (uint8_t i = 0U; i < LOG_NUM_BLOCKS; i++) {
        uintptr_t offset = (uintptr_t)s_pool.aui8_block[i] - (uintptr_t)&s_pool;
        TEST_ASSERT_EQUAL_UINT32(0U, offset % 4U);
    }
}
