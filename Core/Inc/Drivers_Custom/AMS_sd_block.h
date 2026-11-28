/**
 * @file    AMS_sd_block.h
 * @brief   Raw 512-byte block access to the microSD, for USB recovery mode
 *          (USB_DEVICE/App/usbd_storage_if.c). No file system: the PC sees
 *          the card's sectors as they are.
 *
 *          Moves bytes only. Goes through the same FatFs BSP functions the
 *          logger uses (FATFS/Target/bsp_driver_sd.c), so the SDIO setup is
 *          exactly the one validated in normal mode: BSP_SD_Init() =
 *          HAL_SD_Init(&hsd) + 4-bit bus. Nothing here touches hsd.Init.
 *
 *          POLLING only (BSP_SD_ReadBlocks / BSP_SD_WriteBlocks). The USB
 *          MSC class calls these from the OTG_FS interrupt: the DMA path of
 *          sd_diskio.c needs RTOS queues, and waiting for a DMA interrupt of
 *          the same priority inside the OTG interrupt would never return.
 *          Timeouts use HAL_GetTick(), so the HAL tick (TIM7) must have a
 *          higher priority than OTG_FS while this runs (recovery mode sets it).
 *
 *          Single caller context: the OTG interrupt (plus b_SdBlock_InitIfInserted once
 *          before USB starts). The status getters only read flags, never the
 *          SD bus, so the main loop can call them safely.
 */
#ifndef DRIVERS_CUSTOM_AMS_SD_BLOCK_H_
#define DRIVERS_CUSTOM_AMS_SD_BLOCK_H_

#include <stdint.h>
#include <stdbool.h>

#define SD_BLOCK_SIZE_BYTES          512u
#define SD_BLOCK_TIMEOUT_BASE_MS     100u   /**< per call, plus ...           */
#define SD_BLOCK_TIMEOUT_PER_BLK_MS   10u   /**< ... this per block           */
#define SD_BLOCK_ATTEMPTS              2u   /**< 1 try + 1 retry on failure   */

/**
 * @brief  Card-detect (PG2) check plus one-time init: a newly inserted card
 *         is initialised with BSP_SD_Init() (same path and hsd settings as
 *         FatFs), an already initialised one is left alone, and a removed
 *         one is forgotten so re-inserting it works without a reset.
 *         Initialising a card takes a while (identification at 400 kHz):
 *         when called from the OTG interrupt on a hot insert, USB is paused
 *         meanwhile.
 * @retval true  card present and initialised.
 */
bool b_SdBlock_InitIfInserted(void);

/**
 * @brief  Query only: the card is initialised and idle (TRANSFER state),
 *         ready for a read or write. One state query, no waiting, no init.
 */
bool b_SdBlock_IsInTransferState(void);

/**
 * @brief  Card size in 512-byte blocks.
 * @retval false  NULL argument, card not initialised, or block size != 512
 *                (FatFs is built with _MAX_SS 512).
 */
bool b_SdBlock_GetCapacity(uint32_t *p_blk_nbr, uint16_t *p_blk_size);

/**
 * @brief  Reads / writes ui32_blk_count blocks from block ui32_blk_addr.
 *         Waits for the TRANSFER state before and after (a write keeps the
 *         card busy while it programs), timeout
 *         SD_BLOCK_TIMEOUT_BASE_MS + SD_BLOCK_TIMEOUT_PER_BLK_MS * blocks.
 *         Retried once on failure.
 * @retval false  NULL buffer, 0 blocks, card not initialised, or failed twice.
 */
bool b_SdBlock_Read(uint8_t *p_buf, uint32_t ui32_blk_addr, uint32_t ui32_blk_count);
bool b_SdBlock_Write(const uint8_t *p_buf, uint32_t ui32_blk_addr, uint32_t ui32_blk_count);

/** Successful read/write calls so far (activity LED). Flag read only. */
uint32_t ui32_SdBlock_GetTransferCount(void);

/** true = card initialised and the last read/write did not fail. Flag read only. */
bool b_SdBlock_IsHealthy(void);

#endif /* DRIVERS_CUSTOM_AMS_SD_BLOCK_H_ */
