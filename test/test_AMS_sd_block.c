/**
 * @file    test_AMS_sd_block.c
 * @brief   Unit tests for Drivers_Custom/AMS_sd_block.c — FatFs BSP SD
 *          functions mocked (test/vendor_stubs/bsp_driver_sd.h), HAL_GetTick
 *          mocked through the stub main.h with a fake clock.
 *
 *          The driver keeps its state in file-scope statics. setUp() makes
 *          it forget the card (card-detect says "removed"), so every test
 *          starts uninitialised; the transfer counter only ever grows, so
 *          tests compare it before/after instead of to a fixed value.
 */

#include "unity.h"
#include "mock_main.h"
#include "mock_bsp_driver_sd.h"
#include "Drivers_Custom/AMS_sd_block.h"

TEST_SOURCE_FILE("Drivers_Custom/AMS_sd_block.c")

/* Fake millisecond clock: each HAL_GetTick() call advances it */
static uint32_t s_now_ms;
static uint32_t s_step_ms;
static uint32_t prv_fake_tick(int cmock_num_calls)
{
    (void)cmock_num_calls;
    s_now_ms += s_step_ms;
    return s_now_ms;
}

static uint8_t s_buf[4u * SD_BLOCK_SIZE_BYTES];

void setUp(void)
{
    s_now_ms  = 0u;
    s_step_ms = 1u;
    HAL_GetTick_StubWithCallback(prv_fake_tick);

    BSP_SD_IsDetected_ExpectAndReturn(SD_NOT_PRESENT);   /* forget any card */
    TEST_ASSERT_FALSE(b_SdBlock_InitIfInserted());
}

void tearDown(void) {}

static void prv_init_ok(void)
{
    BSP_SD_IsDetected_ExpectAndReturn(SD_PRESENT);
    BSP_SD_Init_ExpectAndReturn(MSD_OK);
    TEST_ASSERT_TRUE(b_SdBlock_InitIfInserted());
}

static uint32_t prv_timeout(uint32_t ui32_blocks)
{
    return SD_BLOCK_TIMEOUT_BASE_MS + SD_BLOCK_TIMEOUT_PER_BLK_MS * ui32_blocks;
}

/* =========================================================================
 * Init / ready
 * ========================================================================= */

void test_Read_before_init_fails_without_touching_the_card(void)
{
    TEST_ASSERT_FALSE(b_SdBlock_Read(s_buf, 0u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_Write(s_buf, 0u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_IsHealthy());
}

void test_Init_without_card_does_not_call_bsp_init(void)
{
    BSP_SD_IsDetected_ExpectAndReturn(SD_NOT_PRESENT);
    TEST_ASSERT_FALSE(b_SdBlock_InitIfInserted());
}

void test_Init_runs_bsp_init_once(void)
{
    prv_init_ok();
    BSP_SD_IsDetected_ExpectAndReturn(SD_PRESENT);   /* no second BSP_SD_Init */
    TEST_ASSERT_TRUE(b_SdBlock_InitIfInserted());
    TEST_ASSERT_TRUE(b_SdBlock_IsHealthy());
}

void test_Init_failure_is_retried_on_next_call(void)
{
    BSP_SD_IsDetected_ExpectAndReturn(SD_PRESENT);
    BSP_SD_Init_ExpectAndReturn(MSD_ERROR);
    TEST_ASSERT_FALSE(b_SdBlock_InitIfInserted());
    TEST_ASSERT_FALSE(b_SdBlock_IsHealthy());

    prv_init_ok();
}

void test_IsInTransferState_is_false_before_init_without_touching_the_card(void)
{
    TEST_ASSERT_FALSE(b_SdBlock_IsInTransferState());
}

void test_IsInTransferState_only_queries_the_card_state(void)
{
    prv_init_ok();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    TEST_ASSERT_TRUE(b_SdBlock_IsInTransferState());

    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_BUSY);
    TEST_ASSERT_FALSE(b_SdBlock_IsInTransferState());
}

/* What STORAGE_IsReady_FS does: InitIfInserted, then IsInTransferState */
void test_Hot_insert_is_initialised_then_ready(void)
{
    BSP_SD_IsDetected_ExpectAndReturn(SD_NOT_PRESENT);
    TEST_ASSERT_FALSE(b_SdBlock_InitIfInserted());

    BSP_SD_IsDetected_ExpectAndReturn(SD_PRESENT);
    BSP_SD_Init_ExpectAndReturn(MSD_OK);
    TEST_ASSERT_TRUE(b_SdBlock_InitIfInserted());
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    TEST_ASSERT_TRUE(b_SdBlock_IsInTransferState());
}

/* Pull the card and put it back: initialised again, no reset needed */
void test_Removed_card_is_initialised_again_when_reinserted(void)
{
    prv_init_ok();
    BSP_SD_IsDetected_ExpectAndReturn(SD_NOT_PRESENT);
    TEST_ASSERT_FALSE(b_SdBlock_InitIfInserted());
    TEST_ASSERT_FALSE(b_SdBlock_IsInTransferState());   /* forgotten: no card query */
    TEST_ASSERT_FALSE(b_SdBlock_Read(s_buf, 0u, 1u));

    prv_init_ok();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    TEST_ASSERT_TRUE(b_SdBlock_IsInTransferState());
}

/* =========================================================================
 * Capacity
 * ========================================================================= */

void test_Capacity_reports_logical_blocks_of_512(void)
{
    prv_init_ok();
    HAL_SD_CardInfoTypeDef info = { .LogBlockNbr = 15523840u, .LogBlockSize = 512u };
    BSP_SD_GetCardInfo_ExpectAnyArgs();
    BSP_SD_GetCardInfo_ReturnThruPtr_CardInfo(&info);

    uint32_t blocks = 0u;
    uint16_t size = 0u;
    TEST_ASSERT_TRUE(b_SdBlock_GetCapacity(&blocks, &size));
    TEST_ASSERT_EQUAL_UINT32(15523840u, blocks);
    TEST_ASSERT_EQUAL_UINT16(512u, size);
}

void test_Capacity_rejects_block_size_other_than_512(void)
{
    prv_init_ok();
    HAL_SD_CardInfoTypeDef info = { .LogBlockNbr = 1000u, .LogBlockSize = 1024u };
    BSP_SD_GetCardInfo_ExpectAnyArgs();
    BSP_SD_GetCardInfo_ReturnThruPtr_CardInfo(&info);

    uint32_t blocks = 0u;
    uint16_t size = 0u;
    TEST_ASSERT_FALSE(b_SdBlock_GetCapacity(&blocks, &size));
}

void test_Capacity_needs_init_and_outputs(void)
{
    uint32_t blocks = 0u;
    uint16_t size = 0u;
    TEST_ASSERT_FALSE(b_SdBlock_GetCapacity(&blocks, &size));   /* not initialised */
    prv_init_ok();
    TEST_ASSERT_FALSE(b_SdBlock_GetCapacity(NULL, &size));
    TEST_ASSERT_FALSE(b_SdBlock_GetCapacity(&blocks, NULL));
}

/* =========================================================================
 * Read / write
 * ========================================================================= */

void test_Read_waits_reads_and_waits_again(void)
{
    prv_init_ok();
    const uint32_t before = ui32_SdBlock_GetTransferCount();

    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_ReadBlocks_ExpectAndReturn(NULL, 2048u, 4u, prv_timeout(4u), MSD_OK);
    BSP_SD_ReadBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);

    TEST_ASSERT_TRUE(b_SdBlock_Read(s_buf, 2048u, 4u));
    TEST_ASSERT_EQUAL_UINT32(before + 1u, ui32_SdBlock_GetTransferCount());
    TEST_ASSERT_TRUE(b_SdBlock_IsHealthy());
}

void test_Read_waits_while_the_card_is_busy(void)
{
    prv_init_ok();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_BUSY);
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_BUSY);
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_ReadBlocks_ExpectAndReturn(NULL, 0u, 1u, prv_timeout(1u), MSD_OK);
    BSP_SD_ReadBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);

    TEST_ASSERT_TRUE(b_SdBlock_Read(s_buf, 0u, 1u));
}

void test_Read_error_is_retried_once(void)
{
    prv_init_ok();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_ReadBlocks_ExpectAndReturn(NULL, 7u, 1u, prv_timeout(1u), MSD_ERROR);
    BSP_SD_ReadBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_ReadBlocks_ExpectAndReturn(NULL, 7u, 1u, prv_timeout(1u), MSD_OK);
    BSP_SD_ReadBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);

    TEST_ASSERT_TRUE(b_SdBlock_Read(s_buf, 7u, 1u));
}

void test_Read_failing_twice_returns_false_and_flags_error(void)
{
    prv_init_ok();
    const uint32_t before = ui32_SdBlock_GetTransferCount();
    for (int i = 0; i < (int)SD_BLOCK_ATTEMPTS; i++) {
        BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
        BSP_SD_ReadBlocks_ExpectAndReturn(NULL, 7u, 1u, prv_timeout(1u), MSD_ERROR);
        BSP_SD_ReadBlocks_IgnoreArg_pData();
    }

    TEST_ASSERT_FALSE(b_SdBlock_Read(s_buf, 7u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_IsHealthy());
    TEST_ASSERT_EQUAL_UINT32(before, ui32_SdBlock_GetTransferCount());
}

/* Card stuck busy: each attempt gives up after the timeout, no read issued */
void test_Read_card_stuck_busy_times_out(void)
{
    prv_init_ok();
    s_step_ms = 60u;   /* 2 polls per attempt pass the 110 ms timeout */
    BSP_SD_GetCardState_IgnoreAndReturn(SD_TRANSFER_BUSY);

    TEST_ASSERT_FALSE(b_SdBlock_Read(s_buf, 0u, 1u));
}

/* After a write the card stays busy programming: the driver waits for it */
void test_Write_waits_for_programming_to_finish(void)
{
    prv_init_ok();
    const uint32_t before = ui32_SdBlock_GetTransferCount();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_WriteBlocks_ExpectAndReturn(NULL, 100u, 2u, prv_timeout(2u), MSD_OK);
    BSP_SD_WriteBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_BUSY);
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);

    TEST_ASSERT_TRUE(b_SdBlock_Write(s_buf, 100u, 2u));
    TEST_ASSERT_EQUAL_UINT32(before + 1u, ui32_SdBlock_GetTransferCount());
}

/* A failed write followed by a good one clears the error flag */
void test_Write_success_clears_previous_error(void)
{
    prv_init_ok();
    for (int i = 0; i < (int)SD_BLOCK_ATTEMPTS; i++) {
        BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
        BSP_SD_WriteBlocks_ExpectAndReturn(NULL, 1u, 1u, prv_timeout(1u), MSD_ERROR);
        BSP_SD_WriteBlocks_IgnoreArg_pData();
    }
    TEST_ASSERT_FALSE(b_SdBlock_Write(s_buf, 1u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_IsHealthy());

    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    BSP_SD_WriteBlocks_ExpectAndReturn(NULL, 1u, 1u, prv_timeout(1u), MSD_OK);
    BSP_SD_WriteBlocks_IgnoreArg_pData();
    BSP_SD_GetCardState_ExpectAndReturn(SD_TRANSFER_OK);
    TEST_ASSERT_TRUE(b_SdBlock_Write(s_buf, 1u, 1u));
    TEST_ASSERT_TRUE(b_SdBlock_IsHealthy());
}

void test_Read_write_reject_null_buffer_or_zero_blocks(void)
{
    prv_init_ok();
    TEST_ASSERT_FALSE(b_SdBlock_Read(NULL, 0u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_Read(s_buf, 0u, 0u));
    TEST_ASSERT_FALSE(b_SdBlock_Write(NULL, 0u, 1u));
    TEST_ASSERT_FALSE(b_SdBlock_Write(s_buf, 0u, 0u));
}
