/**
 * @file    AMS_ivt_parser.c
 * @brief   IVT-S result frame decoder. See AMS_ivt_parser.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_ivt_parser.h"
#include <stddef.h>

/* Big endian: DB2 is the most significant byte. Built in uint32_t, then
 * reinterpreted, so negative values need no sign tricks. */
static int32_t prv_i32_read_be(const uint8_t *p_bytes)
{
    const uint32_t ui32_raw = ((uint32_t)p_bytes[0] << 24U)
                            | ((uint32_t)p_bytes[1] << 16U)
                            | ((uint32_t)p_bytes[2] << 8U)
                            |  (uint32_t)p_bytes[3];
    return (int32_t)ui32_raw;
}

CanParseResult_t e_IvtParser_ParseResult(const uint8_t *p_data, uint8_t ui8_dlc, IvtResult_t *p_out)
{
    if ((p_data == NULL) || (p_out == NULL)) {
        return CAN_PARSE_INVALID_ARG;
    }
    if (ui8_dlc < CAN_IVT_RESULT_DLC) {
        return CAN_PARSE_BAD_DLC;
    }
    if (p_data[0] > CAN_IVT_MUX_MAX) {
        return CAN_PARSE_BAD_CONTENT;
    }

    p_out->ui8_mux        = p_data[0];
    p_out->ui8_counter    = (uint8_t)(p_data[1] & CAN_IVT_COUNTER_MASK);
    p_out->ui8_state_bits = (uint8_t)(p_data[1] >> 4U);
    p_out->i32_value      = prv_i32_read_be(&p_data[2]);
    return CAN_PARSE_OK;
}

uint8_t ui8_IvtParser_FramesLost(uint8_t ui8_counter_prev, uint8_t ui8_counter_now)
{
    return (uint8_t)((ui8_counter_now - ui8_counter_prev - 1U) & CAN_IVT_COUNTER_MASK);
}

/* --- one function per channel: the frame is already decoded, mux checked --- */

static void prv_apply_current(const IvtResult_t *p_result, AMS_PackCurrent_Data_t *p_state)
{
    if (p_state->ui32_frames_rx > 0U) {
        p_state->ui32_frames_lost += ui8_IvtParser_FramesLost(p_state->ui8_last_counter, p_result->ui8_counter);
    }
    p_state->ui32_frames_rx++;
    p_state->ui8_last_counter    = p_result->ui8_counter;
    p_state->i32_pack_current_mA = p_result->i32_value;
    p_state->ui8_state_bits      = p_result->ui8_state_bits;
    p_state->b_overcurrent       = (p_result->ui8_state_bits & CAN_IVT_STATE_OVERCURRENT) != 0U;
    p_state->b_result_invalid    = (p_result->ui8_state_bits & CAN_IVT_STATE_RESULT_INVALID) != 0U;
    p_state->b_measurement_error = (p_result->ui8_state_bits & CAN_IVT_STATE_ANY_MEAS_ERROR) != 0U;
    p_state->b_system_error      = (p_result->ui8_state_bits & CAN_IVT_STATE_SYSTEM_ERROR) != 0U;
}

static void prv_apply_temperature(const IvtResult_t *p_result, AMS_PackCurrent_Data_t *p_state)
{
    /* 0.1 degC -> cC; the sensor range (-50..200 degC) fits, the clamp only guards garbage */
    const int64_t i64_cC = (int64_t)p_result->i32_value * 10;
    p_state->i16_sensor_temp_cC = (int16_t)((i64_cC > INT16_MAX) ? INT16_MAX
                                           : ((i64_cC < INT16_MIN) ? INT16_MIN : i64_cC));
}

static void prv_apply_charge(const IvtResult_t *p_result, AMS_PackCurrent_Data_t *p_state)
{
    p_state->i32_charge_As = p_result->i32_value;
}

typedef struct {
    uint32_t ui32_id;
    uint8_t  ui8_mux;
    uint8_t  ui8_seen_bit;
    void   (*pfn_apply)(const IvtResult_t *p_result, AMS_PackCurrent_Data_t *p_state);
} IvtChannel_t;

static const IvtChannel_t s_channels[] = {
    { CAN_ID_IVT_RESULT_I,  CAN_IVT_MUX_CURRENT,     CAN_IVT_SEEN_CURRENT,     prv_apply_current     },
    { CAN_ID_IVT_RESULT_T,  CAN_IVT_MUX_TEMPERATURE, CAN_IVT_SEEN_TEMPERATURE, prv_apply_temperature },
    { CAN_ID_IVT_RESULT_AS, CAN_IVT_MUX_CHARGE,      CAN_IVT_SEEN_CHARGE,      prv_apply_charge      },
};

static const IvtChannel_t *prv_find_channel(uint32_t ui32_id)
{
    for (uint32_t ui32_idx = 0U; ui32_idx < (sizeof(s_channels) / sizeof(s_channels[0])); ui32_idx++) {
        if (s_channels[ui32_idx].ui32_id == ui32_id) {
            return &s_channels[ui32_idx];
        }
    }
    return NULL;
}

CanParseResult_t e_IvtParser_Apply(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc,
                                   AMS_PackCurrent_Data_t *p_state)
{
    if (p_state == NULL) {
        return CAN_PARSE_INVALID_ARG;
    }
    const IvtChannel_t *p_channel = prv_find_channel(ui32_id);
    if (p_channel == NULL) {
        return CAN_PARSE_UNKNOWN_ID;
    }
    IvtResult_t result;
    const CanParseResult_t e_parse = e_IvtParser_ParseResult(p_data, ui8_dlc, &result);
    if (e_parse != CAN_PARSE_OK) {
        return e_parse;
    }
    if (result.ui8_mux != p_channel->ui8_mux) {
        return CAN_PARSE_BAD_CONTENT;
    }
    p_channel->pfn_apply(&result, p_state);
    p_state->ui8_results_seen_mask |= p_channel->ui8_seen_bit;
    return CAN_PARSE_OK;
}
