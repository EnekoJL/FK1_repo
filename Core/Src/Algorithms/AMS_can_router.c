/**
 * @file    AMS_can_router.c
 * @brief   CAN2 frame router. See AMS_can_router.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_can_router.h"
#include "AMS_CanConfig.h"

CanRoute_t e_CanRouter_Classify(uint32_t ui32_id)
{
    switch (ui32_id) {
        case CAN_ID_SEVCON_TPDO1:
        case CAN_ID_SEVCON_TPDO2:
        case CAN_ID_SEVCON_TPDO3:
        case CAN_ID_SEVCON_TPDO4:
            return CAN_ROUTE_SEVCON_PDO;
        case CAN_ID_IVT_RESULT_I:
        case CAN_ID_IVT_RESULT_T:
        case CAN_ID_IVT_RESULT_AS:
            return CAN_ROUTE_IVT_RESULT;
        default:
            return CAN_ROUTE_UNKNOWN;
    }
}
