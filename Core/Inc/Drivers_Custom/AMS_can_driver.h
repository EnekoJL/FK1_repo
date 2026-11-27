/**
 * @file    AMS_can_driver.h
 * @brief   Custom CAN driver for AMS project.
 *          Provides a clean abstraction over STM32 HAL CAN.
 */

#ifndef DRIVERS_CUSTOM_AMS_CAN_DRIVER_H_
#define DRIVERS_CUSTOM_AMS_CAN_DRIVER_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

void vd_AMS_CAN_Init(CAN_HandleTypeDef *hcan);

/**
 * @brief Starts the CAN peripheral and enables the RX FIFO0 interrupts
 *        (message pending + overrun, both on the RX0 vector).
 * @retval true  started.
 * @retval false no handle (vd_AMS_CAN_Init not called) or HAL error.
 */
bool b_AMS_CAN_Start(void);

/**
 * @brief Configures a standard ID mask filter for CAN RX.
 * @param id   The ID to match.
 * @param mask The mask (1 means bit must match).
 * @param bank The filter bank to use.
 * @retval true  filter active.
 * @retval false no handle or HAL error.
 */
bool b_AMS_CAN_ConfigureFilter(uint32_t id, uint32_t mask, uint32_t bank);

#endif /* DRIVERS_CUSTOM_AMS_CAN_DRIVER_H_ */
