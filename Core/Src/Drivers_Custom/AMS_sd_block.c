/**
 * @file    AMS_sd_block.c
 * @brief   See AMS_sd_block.h.
 */

#include "Drivers_Custom/AMS_sd_block.h"
#include "bsp_driver_sd.h"
#include "main.h"
#include <stddef.h>

/* Written from the OTG interrupt, read from the recovery main loop. */
static volatile bool     s_b_initialized   = false;
static volatile bool     s_b_last_failed   = false;
static volatile uint32_t s_ui32_transfers  = 0u;

static uint32_t prv_timeout_ms(uint32_t ui32_blk_count)
{
    return SD_BLOCK_TIMEOUT_BASE_MS + (SD_BLOCK_TIMEOUT_PER_BLK_MS * ui32_blk_count);
}

/** Polls the card state until TRANSFER (idle) or the timeout. */
static bool prv_wait_transfer_state(uint32_t ui32_timeout_ms)
{
    const uint32_t ui32_start_ms = HAL_GetTick();
    while (BSP_SD_GetCardState() != SD_TRANSFER_OK) {
        if ((HAL_GetTick() - ui32_start_ms) >= ui32_timeout_ms) {
            return false;
        }
    }
    return true;
}

/** Records the outcome of one read/write call (health flag + transfer counter). */
static bool prv_record_transfer_result(bool b_ok)
{
    s_b_last_failed = !b_ok;
    if (b_ok) {
        s_ui32_transfers++;
    }
    return b_ok;
}

bool b_SdBlock_InitIfInserted(void)
{
    if (BSP_SD_IsDetected() != SD_PRESENT) {
        s_b_initialized = false;
        return false;
    }
    if (!s_b_initialized) {
        s_b_initialized = (BSP_SD_Init() == MSD_OK);
    }
    return s_b_initialized;
}

bool b_SdBlock_IsInTransferState(void)
{
    return s_b_initialized && (BSP_SD_GetCardState() == SD_TRANSFER_OK);
}

bool b_SdBlock_GetCapacity(uint32_t *p_blk_nbr, uint16_t *p_blk_size)
{
    if (p_blk_nbr == NULL || p_blk_size == NULL || !s_b_initialized) {
        return false;
    }
    HAL_SD_CardInfoTypeDef info = {0};
    BSP_SD_GetCardInfo(&info);
    if (info.LogBlockSize != SD_BLOCK_SIZE_BYTES || info.LogBlockNbr == 0u) {
        return false;
    }
    *p_blk_nbr  = info.LogBlockNbr;
    *p_blk_size = (uint16_t)SD_BLOCK_SIZE_BYTES;
    return true;
}

bool b_SdBlock_Read(uint8_t *p_buf, uint32_t ui32_blk_addr, uint32_t ui32_blk_count)
{
    if (p_buf == NULL || ui32_blk_count == 0u || !s_b_initialized) {
        return false;
    }
    const uint32_t ui32_timeout_ms = prv_timeout_ms(ui32_blk_count);
    for (uint32_t ui32_try = 0u; ui32_try < SD_BLOCK_ATTEMPTS; ui32_try++) {
        if (prv_wait_transfer_state(ui32_timeout_ms) &&
            (BSP_SD_ReadBlocks((uint32_t *)(void *)p_buf, ui32_blk_addr, ui32_blk_count,
                               ui32_timeout_ms) == MSD_OK) &&
            prv_wait_transfer_state(ui32_timeout_ms)) {
            return prv_record_transfer_result(true);
        }
    }
    return prv_record_transfer_result(false);
}

bool b_SdBlock_Write(const uint8_t *p_buf, uint32_t ui32_blk_addr, uint32_t ui32_blk_count)
{
    if (p_buf == NULL || ui32_blk_count == 0u || !s_b_initialized) {
        return false;
    }
    const uint32_t ui32_timeout_ms = prv_timeout_ms(ui32_blk_count);
    for (uint32_t ui32_try = 0u; ui32_try < SD_BLOCK_ATTEMPTS; ui32_try++) {
        /* BSP takes a non-const pointer but only reads from it */
        if (prv_wait_transfer_state(ui32_timeout_ms) &&
            (BSP_SD_WriteBlocks((uint32_t *)(uintptr_t)p_buf, ui32_blk_addr, ui32_blk_count,
                                ui32_timeout_ms) == MSD_OK) &&
            prv_wait_transfer_state(ui32_timeout_ms)) {
            return prv_record_transfer_result(true);
        }
    }
    return prv_record_transfer_result(false);
}

uint32_t ui32_SdBlock_GetTransferCount(void)
{
    return s_ui32_transfers;
}

bool b_SdBlock_IsHealthy(void)
{
    return s_b_initialized && !s_b_last_failed;
}
