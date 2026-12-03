/**
 * @file    AMS_sevcon_parser.h
 * @brief   Pure decoder of the Sevcon Gen4 inverter TPDO frames (CANopen
 *          node 1, 0x181..0x481, little endian). Zero HAL, FreeRTOS, printf
 *          or Broker — 100 % host-testable.
 *          Frame layout and scaling: docs/architecture/CAN_Protocol.md.
 */

#ifndef ALGORITHMS_AMS_SEVCON_PARSER_H_
#define ALGORITHMS_AMS_SEVCON_PARSER_H_

#include <stdint.h>
#include "AMS_DataStructs.h"
#include "AMS_CanConfig.h"

/**
 * @brief  Applies one TPDO frame to *p_out: writes only the fields that TPDO
 *         carries and sets its bit in p_out->ui8_tpdo_seen_mask. The other
 *         fields keep their values, so the caller accumulates the four TPDOs
 *         in one struct.
 *
 * @param  ui32_id   Standard 11-bit CAN identifier.
 * @param  p_data    Payload (at least ui8_dlc bytes).
 * @param  ui8_dlc   Payload length; must be exactly CAN_SEVCON_TPDOn_DLC of
 *                   that TPDO (another length = another mapping).
 * @param  p_out     Accumulated powertrain state.
 * @return CAN_PARSE_OK, or why nothing was written (UNKNOWN_ID, BAD_DLC,
 *         INVALID_ARG). *p_out is untouched on any failure.
 */
CanParseResult_t e_SevconParser_Apply(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc,
                                      AMS_Powertrain_Data_t *p_out);

#endif /* ALGORITHMS_AMS_SEVCON_PARSER_H_ */
