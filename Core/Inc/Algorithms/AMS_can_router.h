/**
 * @file    AMS_can_router.h
 * @brief   Pure CAN2 frame router: which node / handler a standard ID belongs
 *          to. The CAN task switches on the result, so adding a node = one
 *          enum value + its IDs here + one handler in the task.
 *          Zero HAL, FreeRTOS, printf or Broker.
 */

#ifndef ALGORITHMS_AMS_CAN_ROUTER_H_
#define ALGORITHMS_AMS_CAN_ROUTER_H_

#include <stdint.h>

typedef enum {
    CAN_ROUTE_UNKNOWN = 0,   /**< Not in the bus map (should not pass the filters) */
    CAN_ROUTE_SEVCON_PDO,    /**< Inverter TPDO1..4 -> Algorithms/AMS_sevcon_parser */
    CAN_ROUTE_IVT_RESULT     /**< IVT-S result (I, T, As) -> Algorithms/AMS_ivt_parser */
} CanRoute_t;

/** @brief Route of a standard 11-bit CAN ID (AMS_CanConfig.h map). */
CanRoute_t e_CanRouter_Classify(uint32_t ui32_id);

#endif /* ALGORITHMS_AMS_CAN_ROUTER_H_ */
