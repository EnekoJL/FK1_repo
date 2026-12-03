/**
 * @file    AMS_CAN_Task.h
 * @brief   RTOS task for CAN2 reception (receive only): inverter (Sevcon Gen4)
 *          and pack current sensor (Isabellenhütte IVT-S).
 *
 *   CAN2_RX0 ISR (HAL_CAN_RxFifo0MsgPendingCallback in main.c)
 *     └─> vd_CAN_RxQueue_PostFromISR()   [ISR-safe: copy the frame into the queue]
 *           └─> osMessageQueue (CAN_RX_QUEUE_CAPACITY slots)
 *                 └─> vd_CAN_Manager_TaskProcess()  [thread: b_CAN_Task_Step() forever]
 *                       └─> b_CAN_Task_Step()       [route by ID, decode, publish]
 *
 * Bus map, filters and frame layouts: AMS_CanConfig.h and
 * docs/architecture/CAN_Protocol.md.
 *
 * Usage (from main.c task entry):
 *   void CAN_Start(void *argument) {
 *       vd_CAN_Task_Init(&hcan2);
 *       vd_CAN_Manager_TaskProcess();
 *   }
 */

#ifndef MIDDLEWARE_AMS_CAN_TASK_H_
#define MIDDLEWARE_AMS_CAN_TASK_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include "main.h"

/**
 * @brief Reception counters since vd_CAN_Task_Init(), for the bench
 *        (Live Expressions 'AMS_CAN_Task.c'::s_rx_stats). Counted instead of
 *        printed per frame (<= 1 Hz console rule).
 */
typedef struct {
    uint32_t ui32_queue_drops;   /**< ISR found the queue full: frame lost */
    uint32_t ui32_sevcon_pdo;    /**< Inverter TPDOs decoded */
    uint32_t ui32_ivt_results;   /**< IVT-S result frames decoded (I, T, As) */
    uint32_t ui32_unknown_id;    /**< ID not in the bus map */
    uint32_t ui32_bad_dlc;       /**< Known ID, payload length is not its mapped one */
    uint32_t ui32_bad_content;   /**< Right size, impossible content (e.g. IVT-S mux not current) */
    uint32_t ui32_broker_fails;  /**< Broker write timed out */
    uint32_t ui32_fifo0_overruns; /**< bxCAN RX FIFO0 overrun events (3 mailboxes
                                       full, >= 1 frame lost each): the ISR
                                       was too late to drain the FIFO */
} CAN_RxStats_t;

/**
 * @brief Initializes CAN reception: counters, RX queue (created once),
 *        driver binding, one filter per bus-map ID, peripheral start with
 *        the RX FIFO0 interrupt. No queue, a filter or the start failing ->
 *        Error_Handler(). Call once from CAN_Start() before the task loop.
 *
 * @param phcan  CAN2 peripheral handle.
 */
void vd_CAN_Task_Init(CAN_HandleTypeDef *phcan);

/**
 * @brief BENCH ONLY (FEATURE_SIM_DATA_ENABLE): counters and RX queue as
 *        vd_CAN_Task_Init(), but CAN2 is not touched (no filters, no start).
 *        The frames then come from b_CAN_RxQueue_Post(). No queue -> Error_Handler().
 */
void vd_CAN_Task_InitNoBus(void);

/**
 * @brief Posts one frame into the RX queue from TASK context (the bench
 *        simulation). Never blocks: a full queue is a counted drop.
 * @return true if queued; false for a full queue, no queue yet or NULL data.
 */
bool b_CAN_RxQueue_Post(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc);

/** @brief Copy of the reception counters. */
CAN_RxStats_t CAN_GetRxStats(void);

/**
 * @brief Posts one received frame into the RX queue. Called from the HAL
 *        RX FIFO0 callback (ISR). Ignores remote frames and NULL arguments;
 *        DLC above 8 is clamped; a full queue is a counted drop.
 * @param rx_header  Received message header.
 * @param rx_data    8-byte raw payload.
 */
void vd_CAN_RxQueue_PostFromISR(CAN_RxHeaderTypeDef *rx_header, uint8_t rx_data[8]);

/**
 * @brief Counts the CAN errors reported by the HAL. Called from
 *        HAL_CAN_ErrorCallback (ISR) with HAL_CAN_GetError(); the caller then
 *        clears the code (HAL_CAN_ResetError), because the HAL ORs new errors
 *        into it. Only the RX FIFO0 overrun bit is counted (the only error
 *        interrupt enabled); other bits are ignored.
 * @param ui32_hal_error_code  HAL_CAN_ERROR_* bit mask.
 */
void vd_CAN_CountErrorsFromISR(uint32_t ui32_hal_error_code);

/**
 * @brief One frame: waits up to ui32_timeout_ticks for a packet, routes it by
 *        ID (Algorithms/AMS_can_router.h) and runs that node's handler
 *        (decode + Broker publish, or count).
 *
 * @param ui32_timeout_ticks  osMessageQueueGet timeout in RTOS ticks (1 tick
 *                            = 1 ms here), or osWaitForever.
 * @retval true   A packet was dequeued and handled (decoded or counted).
 * @retval false  Queue not created, or no packet before the timeout.
 */
bool b_CAN_Task_Step(uint32_t ui32_timeout_ticks);

/** @brief Thread loop: b_CAN_Task_Step(osWaitForever) forever. */
void vd_CAN_Manager_TaskProcess(void);

#ifdef __cplusplus
}
#endif

#endif /* MIDDLEWARE_AMS_CAN_TASK_H_ */
