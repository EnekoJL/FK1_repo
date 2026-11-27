/**
 * @file    AMS_ivt_parser.h
 * @brief   Pure decoder of the Isabellenhütte IVT-S result frames
 *          (datasheet 1.03, ch. 8.2). Zero HAL, FreeRTOS, printf or Broker.
 *
 *          Result frame, 6 bytes, BIG endian (factory default):
 *            DB0      mux: channel 0x00 (I, mA) .. 0x07 (Wh)
 *            DB1      low nibble = message counter 0..15 (per channel),
 *                     high nibble = state bits (CAN_IVT_STATE_* in AMS_CanConfig.h)
 *            DB2..5   value, signed 32-bit (int32), most significant byte first
 *          Example (datasheet): 01 05 00 00 88 B8 = U1, counter 5, state 0, 35000 mV.
 *          Channels used: I 0x521 (mA), T 0x525 (0.1 degC), As 0x527 (As).
 */

#ifndef ALGORITHMS_AMS_IVT_PARSER_H_
#define ALGORITHMS_AMS_IVT_PARSER_H_

#include <stdint.h>
#include "AMS_CanConfig.h"
#include "AMS_DataStructs.h"

/** One decoded IVT-S result frame, as the sensor sent it (no unit change). */
typedef struct {
    uint8_t ui8_mux;          /**< Channel, 0x00 = current */
    uint8_t ui8_counter;      /**< Message counter, 0..15 */
    uint8_t ui8_state_bits;   /**< CAN_IVT_STATE_* bits */
    int32_t i32_value;        /**< Value in the channel's unit (current: mA) */
} IvtResult_t;

/**
 * @brief  Decodes one result frame into *p_out.
 * @return CAN_PARSE_OK; CAN_PARSE_BAD_DLC if ui8_dlc < CAN_IVT_RESULT_DLC;
 *         CAN_PARSE_BAD_CONTENT if the mux is above CAN_IVT_MUX_MAX;
 *         CAN_PARSE_INVALID_ARG on NULL. *p_out is untouched on any failure.
 */
CanParseResult_t e_IvtParser_ParseResult(const uint8_t *p_data, uint8_t ui8_dlc, IvtResult_t *p_out);

/**
 * @brief  Frames lost between two consecutive frames of the same channel,
 *         from the 4-bit counter: 0 when ui8_counter_now = ui8_counter_prev + 1
 *         (mod 16). A repeated counter reads as 15 lost (it cannot tell
 *         16 missing frames from a repeat).
 */
uint8_t ui8_IvtParser_FramesLost(uint8_t ui8_counter_prev, uint8_t ui8_counter_now);

/**
 * @brief  Applies one result frame to the pack current state, by ID:
 *         - CAN_ID_IVT_RESULT_I:  value (mA), state bits and their flags,
 *           frames received, frames lost (from the counter; not counted on
 *           the first frame, ui32_frames_rx == 0), last counter;
 *         - CAN_ID_IVT_RESULT_T:  sensor temperature, 0.1 degC -> cC
 *           (saturated to int16);
 *         - CAN_ID_IVT_RESULT_AS: charge counter, As.
 *         Each sets its CAN_IVT_SEEN_* bit. State bits come from the current
 *         frame only (bits 2 / 3 cover every result anyway).
 * @return CAN_PARSE_OK; CAN_PARSE_UNKNOWN_ID for any other ID; the
 *         e_IvtParser_ParseResult() failures; CAN_PARSE_BAD_CONTENT if the
 *         mux is not the one of that ID. *p_state is untouched on any failure.
 */
CanParseResult_t e_IvtParser_Apply(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc,
                                   AMS_PackCurrent_Data_t *p_state);

#endif /* ALGORITHMS_AMS_IVT_PARSER_H_ */
