/**
 * @file    AMS_gps_driver.h
 * @brief   Custom GPS driver for AMS project.
 *          Thin HAL wrapper for idle-line UART reception — DMA when the
 *          bound UART has a DMA stream wired (USART6, production), IT
 *          otherwise (USART3, bench testing). See AMS_gps_driver.c's file
 *          header for the full explanation.
 *
 *          Owns the receive buffer, the UART IRQ (NVIC) setup and the HAL
 *          UART callbacks (same pattern as AMS_adc_driver.c). Each received
 *          burst goes to the handler registered by the task, in ISR context.
 *
 * Usage (called from AMS_GPS_Task):
 *   vd_AMS_GPS_Init(&huart6);                    // or &huart3 for bench testing
 *   vd_AMS_GPS_RegisterRxHandler(my_isr_handler);
 *   (void)b_AMS_GPS_StartReceive();              // arms first reception
 *   // The driver re-arms by itself after every burst and after UART errors.
 *   // The task polls b_AMS_GPS_IsReceiving() / ui32_AMS_GPS_GetBurstCount()
 *   // and calls b_AMS_GPS_RestartReceive() if reception stopped or went silent.
 */

#ifndef DRIVERS_CUSTOM_AMS_GPS_DRIVER_H_
#define DRIVERS_CUSTOM_AMS_GPS_DRIVER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * Size of the driver's receive buffer = largest burst one idle-line event
 * can deliver. Fits several back-to-back NMEA sentences (max 82 chars each).
 * AMS_GPS_Task.c sizes its queue packets from this — change it only here.
 */
#define GPS_DMA_BUF_SIZE 256u

/**
 * @brief Called in ISR context with each received burst. Must be ISR-safe
 *        and copy the bytes before returning: the buffer is reused as soon
 *        as reception is re-armed.
 */
typedef void (*GPS_RxHandler_t)(const uint8_t *p_data, uint16_t ui16_size);

/**
 * @brief Binds the driver to a HAL UART handle and enables that UART's IRQ
 *        in the NVIC (priority 5) for USART3 or USART6.
 *        Must be called before vd_AMS_GPS_StartReceive().
 * @param phuart  HAL UART handle (USART6 production, USART3 bench).
 */
void vd_AMS_GPS_Init(UART_HandleTypeDef *phuart);

/**
 * @brief Registers who receives each burst (see GPS_RxHandler_t).
 *        NULL = bursts are dropped (reception still re-armed).
 */
void vd_AMS_GPS_RegisterRxHandler(GPS_RxHandler_t p_handler);

/**
 * @brief Arms (or re-arms) a single idle-line reception (DMA or IT) into
 *        the driver's internal buffer. Called once by the task at init; the
 *        driver re-arms by itself afterwards.
 * @return true if the HAL accepted it. false (HAL_BUSY / HAL_ERROR, or not
 *         initialised) = reception stopped: no more bursts until
 *         b_AMS_GPS_RestartReceive().
 */
bool b_AMS_GPS_StartReceive(void);

/**
 * @brief Task context only. Aborts whatever reception the HAL holds (with
 *        the UART IRQ masked) and arms a new one: recovers a stopped or
 *        stuck reception. Harmless if the GPS is just not sending.
 * @return Same as b_AMS_GPS_StartReceive().
 */
bool b_AMS_GPS_RestartReceive(void);

/**
 * @brief true while a reception is armed (the last arm call returned HAL_OK).
 */
bool b_AMS_GPS_IsReceiving(void);

/**
 * @brief Bursts received on the bound UART since boot (wraps at 2^32).
 *        No change for a while = GPS silent or reception stuck.
 */
uint32_t ui32_AMS_GPS_GetBurstCount(void);

/* HAL UART callbacks defined by this driver (same prototypes as the HAL
 * declares in stm32f4xx_hal_uart.h; repeated here so the host tests, whose
 * stub main.h doesn't declare them, can call them). Called by the HAL in
 * ISR context — never call them from application code. */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_CUSTOM_AMS_GPS_DRIVER_H_ */
