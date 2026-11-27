/**
 * @file    AMS_can_driver.c
 * @brief   Implementation of the custom CAN driver wrappers.
 */

#include "Drivers_Custom/AMS_can_driver.h"
#include <stddef.h>

static CAN_HandleTypeDef *s_hcan = NULL;

void vd_AMS_CAN_Init(CAN_HandleTypeDef *phcan) {
    s_hcan = phcan;
}

bool b_AMS_CAN_Start(void) {
    if (s_hcan == NULL) return false;

    if (HAL_CAN_Start(s_hcan) != HAL_OK) return false;
    /* RX FIFO0 interrupts: message pending + overrun. Both come through the
     * CAN2_RX0 vector (bxCAN FIFO0 interrupt = FMP0 | FULL0 | FOVR0), so no
     * extra NVIC line is needed. The overrun ends in HAL_CAN_ErrorCallback. */
    return (HAL_CAN_ActivateNotification(s_hcan, CAN_IT_RX_FIFO0_MSG_PENDING |
                                                 CAN_IT_RX_FIFO0_OVERRUN) == HAL_OK);
}

bool b_AMS_CAN_ConfigureFilter(uint32_t id, uint32_t mask, uint32_t bank) {
    if (s_hcan == NULL) return false;
    
    CAN_FilterTypeDef canfilterconfig;

    canfilterconfig.FilterActivation = CAN_FILTER_ENABLE;
    canfilterconfig.FilterBank = bank;
    canfilterconfig.FilterFIFOAssignment = CAN_RX_FIFO0;
    /* 32-bit mask mode, register layout: High = STID[10:0] << 5,
     * Low = EXID[12:0] << 3 | IDE << 2 | RTR << 1. The low half compares
     * IDE and RTR against 0, so only standard DATA frames pass: no extended
     * frame and no remote request ever reaches the RX FIFO. */
    canfilterconfig.FilterIdHigh = (uint16_t)(id << 5);
    canfilterconfig.FilterIdLow = 0x0000;                         /* IDE = 0, RTR = 0 */
    canfilterconfig.FilterMaskIdHigh = (uint16_t)(mask << 5);
    canfilterconfig.FilterMaskIdLow = (uint16_t)(CAN_ID_EXT | CAN_RTR_REMOTE); /* 0x0006: check IDE + RTR */
    canfilterconfig.FilterMode = CAN_FILTERMODE_IDMASK;
    canfilterconfig.FilterScale = CAN_FILTERSCALE_32BIT;
    canfilterconfig.SlaveStartFilterBank = 14;

    return (HAL_CAN_ConfigFilter(s_hcan, &canfilterconfig) == HAL_OK);
}
