/**
 * @file    AMS_sim_can.h
 * @brief   BENCH ONLY: builds the CAN frames the Sevcon and the IVT-S would
 *          send, from values in firmware units (pure, host-tested).
 *
 *          The exact inverse of Algorithms/AMS_sevcon_parser.c and
 *          Algorithms/AMS_ivt_parser.c (layouts: docs/architecture/CAN_Protocol.md
 *          in AMS_GitHub, AMS_CanConfig.h). AMS_Sim_Task posts these frames
 *          into the real CAN task queue, so the parsers, the Broker and the
 *          SD log see exactly what the bike would send. Round trip through
 *          the real parsers: exact up to the wire resolution (1/16 A, V,
 *          Nm; 1 A; 1 degC).
 */
#ifndef ALGORITHMS_AMS_SIM_CAN_H_
#define ALGORITHMS_AMS_SIM_CAN_H_

#include <stdbool.h>
#include <stdint.h>
#include "AMS_DataStructs.h"
#include "AMS_CanConfig.h"

/**
 * @brief Sevcon TPDO payload (little endian) for ui32_id
 *        (CAN_ID_SEVCON_TPDO1..4) from the powertrain values, with the
 *        mapped length of that TPDO (CAN_SEVCON_TPDOn_DLC: 8, 8, 8, 7).
 *        Values beyond the wire range are saturated.
 * @return payload length written; 0 (and aui8_out untouched) for an
 *         unknown ID or NULL.
 */
uint8_t ui8_SimCan_EncodeSevcon(uint32_t ui32_id, const AMS_Powertrain_Data_t *p_pt,
                                uint8_t aui8_out[CAN_MAX_DLC]);

/**
 * @brief IVT-S result payload (6 bytes, big endian value): DB0 = mux,
 *        DB1 = state bits << 4 | counter (4 bits each), DB2..5 = value.
 *        NULL ignored.
 */
void vd_SimCan_EncodeIvt(uint8_t ui8_mux, uint8_t ui8_counter, uint8_t ui8_state_bits, int32_t i32_value,
                         uint8_t aui8_out[CAN_IVT_RESULT_DLC]);

#endif /* ALGORITHMS_AMS_SIM_CAN_H_ */
