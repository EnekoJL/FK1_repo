/**
 * @file    bsp_driver_sd.h  (TEST-ONLY STUB — not the real CubeMX file)
 *
 * The real FATFS/Target/bsp_driver_sd.h pulls in stm32f4xx_hal.h. This stub
 * declares only what Drivers_Custom/AMS_sd_block.c uses, with the same
 * names, values and signatures as the real header, so CMock can mock it
 * (mock_bsp_driver_sd.h). Found before the real one because
 * test/vendor_stubs is first in project.yml's include paths (and FATFS/ is
 * not on the host include path at all).
 */
#ifndef __STM32F4_SD_H
#define __STM32F4_SD_H

#include "main.h"   /* HAL_SD_CardInfoTypeDef (stub) */
#include <stdint.h>

#define BSP_SD_CardInfo HAL_SD_CardInfoTypeDef

#define MSD_OK            ((uint8_t)0x00)
#define MSD_ERROR         ((uint8_t)0x01)
#define SD_TRANSFER_OK    ((uint8_t)0x00)
#define SD_TRANSFER_BUSY  ((uint8_t)0x01)
#define SD_PRESENT        ((uint8_t)0x01)
#define SD_NOT_PRESENT    ((uint8_t)0x00)

uint8_t BSP_SD_Init(void);
uint8_t BSP_SD_ReadBlocks(uint32_t *pData, uint32_t ReadAddr, uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_WriteBlocks(uint32_t *pData, uint32_t WriteAddr, uint32_t NumOfBlocks, uint32_t Timeout);
uint8_t BSP_SD_GetCardState(void);
void    BSP_SD_GetCardInfo(HAL_SD_CardInfoTypeDef *CardInfo);
uint8_t BSP_SD_IsDetected(void);

#endif /* __STM32F4_SD_H */
