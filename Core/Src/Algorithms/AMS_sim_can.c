/**
 * @file    AMS_sim_can.c
 * @brief   Sevcon / IVT-S frame builders. See AMS_sim_can.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_sim_can.h"
#include <stddef.h>

#define PRV_THROTTLE_SCALE    32767    /* Q15: 1.0 = 32767 (AMS_sevcon_parser.c) */

static int16_t prv_i16_saturate(int32_t i32_value)
{
    return (int16_t)((i32_value > INT16_MAX) ? INT16_MAX : ((i32_value < INT16_MIN) ? INT16_MIN : i32_value));
}

static int8_t prv_i8_saturate(int32_t i32_value)
{
    return (int8_t)((i32_value > INT8_MAX) ? INT8_MAX : ((i32_value < INT8_MIN) ? INT8_MIN : i32_value));
}

/** Integer division rounded half away from zero. */
static int32_t prv_i32_div_round(int32_t i32_num, int32_t i32_den)
{
    return (i32_num >= 0) ? ((i32_num + (i32_den / 2)) / i32_den) : ((i32_num - (i32_den / 2)) / i32_den);
}

/** Milli-units -> 1/16 units (raw = milli * 16 / 1000 = milli * 2 / 125), rounded. */
static int16_t prv_i16_milli_to_16th(int32_t i32_milli)
{
    return prv_i16_saturate(prv_i32_div_round(i32_milli * 2, 125));
}

/** Tenths of % -> Q15, rounded away from zero so the parser's truncation gives the value back. */
static int16_t prv_i16_throttle_to_q15(int16_t i16_percent_x10)
{
    const int32_t i32_scaled = (int32_t)i16_percent_x10 * PRV_THROTTLE_SCALE;
    const int32_t i32_raw = (i32_scaled >= 0) ? ((i32_scaled + 999) / 1000) : ((i32_scaled - 999) / 1000);
    return prv_i16_saturate(i32_raw);
}

static void prv_write_le16(uint8_t *p_out, int32_t i32_value)
{
    const uint16_t ui16_raw = (uint16_t)i32_value;
    p_out[0] = (uint8_t)(ui16_raw & 0xFFU);
    p_out[1] = (uint8_t)(ui16_raw >> 8U);
}

static void prv_write_le32(uint8_t *p_out, int32_t i32_value)
{
    const uint32_t ui32_raw = (uint32_t)i32_value;
    p_out[0] = (uint8_t)(ui32_raw & 0xFFU);
    p_out[1] = (uint8_t)((ui32_raw >> 8U) & 0xFFU);
    p_out[2] = (uint8_t)((ui32_raw >> 16U) & 0xFFU);
    p_out[3] = (uint8_t)(ui32_raw >> 24U);
}

uint8_t ui8_SimCan_EncodeSevcon(uint32_t ui32_id, const AMS_Powertrain_Data_t *p_pt,
                                uint8_t aui8_out[CAN_MAX_DLC])
{
    if ((p_pt == NULL) || (aui8_out == NULL)) {
        return 0U;
    }
    switch (ui32_id) {
        case CAN_ID_SEVCON_TPDO1:
            prv_write_le16(&aui8_out[0], prv_i16_milli_to_16th(p_pt->i32_target_id_mA));
            prv_write_le16(&aui8_out[2], prv_i16_milli_to_16th(p_pt->i32_target_iq_mA));
            prv_write_le16(&aui8_out[4], prv_i16_milli_to_16th(p_pt->i32_id_mA));
            prv_write_le16(&aui8_out[6], prv_i16_milli_to_16th(p_pt->i32_iq_mA));
            return (uint8_t)CAN_SEVCON_TPDO1_DLC;
        case CAN_ID_SEVCON_TPDO2:
            prv_write_le32(&aui8_out[0], p_pt->i32_inverter_rpm);
            prv_write_le16(&aui8_out[4], prv_i16_milli_to_16th(p_pt->i32_torque_demand_mNm));
            prv_write_le16(&aui8_out[6], prv_i16_milli_to_16th(p_pt->i32_actual_torque_mNm));
            return (uint8_t)CAN_SEVCON_TPDO2_DLC;
        case CAN_ID_SEVCON_TPDO3: {
            /* Battery voltage is unsigned on the wire (uint16, 1/16 V) */
            const int32_t i32_v_raw = prv_i32_div_round((int32_t)p_pt->ui32_battery_voltage_mV * 2, 125);
            prv_write_le16(&aui8_out[0], (i32_v_raw > (int32_t)UINT16_MAX) ? (int32_t)UINT16_MAX : i32_v_raw);
            prv_write_le16(&aui8_out[2], prv_i16_saturate(prv_i32_div_round(p_pt->i32_motor_current_rms_mA, 1000)));
            prv_write_le16(&aui8_out[4], prv_i16_milli_to_16th(p_pt->i32_inverter_battery_current_mA));
            prv_write_le16(&aui8_out[6], prv_i16_saturate(prv_i32_div_round(p_pt->i32_motor_temp_cC, 100)));
            return (uint8_t)CAN_SEVCON_TPDO3_DLC;
        }
        case CAN_ID_SEVCON_TPDO4:
            prv_write_le16(&aui8_out[0], prv_i16_milli_to_16th(p_pt->i32_ud_mV));
            prv_write_le16(&aui8_out[2], prv_i16_milli_to_16th(p_pt->i32_uq_mV));
            prv_write_le16(&aui8_out[4], prv_i16_throttle_to_q15(p_pt->i16_throttle_percent_x10));
            /* Heatsink temperature: int8, whole degC, 7-byte frame (Gen4 bench 2026-12-03) */
            aui8_out[6] = (uint8_t)prv_i8_saturate(prv_i32_div_round(p_pt->i32_heatsink_temp_cC, 100));
            return (uint8_t)CAN_SEVCON_TPDO4_DLC;
        default:
            return 0U;
    }
}

void vd_SimCan_EncodeIvt(uint8_t ui8_mux, uint8_t ui8_counter, uint8_t ui8_state_bits, int32_t i32_value,
                         uint8_t aui8_out[CAN_IVT_RESULT_DLC])
{
    if (aui8_out == NULL) {
        return;
    }
    const uint32_t ui32_raw = (uint32_t)i32_value;
    aui8_out[0] = ui8_mux;
    aui8_out[1] = (uint8_t)(((ui8_state_bits & 0x0FU) << 4U) | (ui8_counter & CAN_IVT_COUNTER_MASK));
    aui8_out[2] = (uint8_t)(ui32_raw >> 24U);
    aui8_out[3] = (uint8_t)((ui32_raw >> 16U) & 0xFFU);
    aui8_out[4] = (uint8_t)((ui32_raw >> 8U) & 0xFFU);
    aui8_out[5] = (uint8_t)(ui32_raw & 0xFFU);
}
