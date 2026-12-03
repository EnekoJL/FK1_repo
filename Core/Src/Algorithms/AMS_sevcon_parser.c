/**
 * @file    AMS_sevcon_parser.c
 * @brief   Pure CANopen TPDO frame decoders for the Sevcon Gen4 inverter.
 *          All multi-byte values are Little-Endian. Fixed-point integer scaling
 *          only (no float). See docs/architecture/CAN_Protocol.md.
 */

#include "Algorithms/AMS_sevcon_parser.h"
#include <stddef.h>

#define PRV_THROTTLE_SCALE_DEN   32767

/* =========================================================================
 * Little-Endian raw readers & fixed-point scaling helpers
 * ========================================================================= */

static uint16_t prv_ui16_read_le(const uint8_t *p_bytes)
{
    return (uint16_t)((uint16_t)p_bytes[0] | ((uint16_t)p_bytes[1] << 8U));
}

static int16_t prv_i16_read_le(const uint8_t *p_bytes)
{
    return (int16_t)prv_ui16_read_le(p_bytes);
}

static int32_t prv_i32_read_le(const uint8_t *p_bytes)
{
    const uint32_t ui32_val = ((uint32_t)p_bytes[0])
                            | ((uint32_t)p_bytes[1] << 8U)
                            | ((uint32_t)p_bytes[2] << 16U)
                            | ((uint32_t)p_bytes[3] << 24U);
    return (int32_t)ui32_val;
}

/** 0.0625 (1/16) units -> milli-units (raw * 1000 / 16 == raw * 125 / 2). */
static int32_t prv_i32_scale_16th_to_milli(int16_t i16_raw)
{
    return ((int32_t)i16_raw * 125) / 2;
}

static uint32_t prv_ui32_scale_16th_to_milli(uint16_t ui16_raw)
{
    return ((uint32_t)ui16_raw * 125U) / 2U;
}

/** Q15 normalized throttle [-1, 1] (scale 1/32767) -> tenths of % [-1000, 1000]. */
static int16_t prv_i16_throttle_to_percent_x10(int16_t i16_raw)
{
    return (int16_t)(((int32_t)i16_raw * 1000) / PRV_THROTTLE_SCALE_DEN);
}

/* =========================================================================
 * Per-TPDO decoders (TPDO1-3: 8 bytes, TPDO4: 7 bytes, from byte 0)
 * ========================================================================= */

static void prv_parse_tpdo1(const uint8_t *aui8_data, AMS_Powertrain_Data_t *p_out)
{
    p_out->i32_target_id_mA = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[0]));
    p_out->i32_target_iq_mA = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[2]));
    p_out->i32_id_mA        = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[4]));
    p_out->i32_iq_mA        = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[6]));
}

static void prv_parse_tpdo2(const uint8_t *aui8_data, AMS_Powertrain_Data_t *p_out)
{
    p_out->i32_inverter_rpm      = prv_i32_read_le(&aui8_data[0]);
    p_out->i32_torque_demand_mNm = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[4]));
    p_out->i32_actual_torque_mNm = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[6]));
}

static void prv_parse_tpdo3(const uint8_t *aui8_data, AMS_Powertrain_Data_t *p_out)
{
    p_out->ui32_battery_voltage_mV  = prv_ui32_scale_16th_to_milli(prv_ui16_read_le(&aui8_data[0]));
    p_out->i32_motor_current_rms_mA = (int32_t)prv_i16_read_le(&aui8_data[2]) * 1000;
    p_out->i32_inverter_battery_current_mA = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[4]));
    p_out->i32_motor_temp_cC        = (int32_t)prv_i16_read_le(&aui8_data[6]) * 100;
}

static void prv_parse_tpdo4(const uint8_t *aui8_data, AMS_Powertrain_Data_t *p_out)
{
    p_out->i32_ud_mV                = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[0]));
    p_out->i32_uq_mV                = prv_i32_scale_16th_to_milli(prv_i16_read_le(&aui8_data[2]));
    p_out->i16_throttle_percent_x10 = prv_i16_throttle_to_percent_x10(prv_i16_read_le(&aui8_data[4]));
    p_out->i32_heatsink_temp_cC     = (int32_t)(int8_t)aui8_data[6] * 100;  /* int8, 1 degC */
}

/* =========================================================================
 * Public API
 * ========================================================================= */

/* Mapped payload length of the TPDO with this seen-mask bit. */
static uint8_t prv_ui8_tpdo_dlc(uint8_t ui8_seen_bit)
{
    switch (ui8_seen_bit) {
        case CAN_SEVCON_SEEN_TPDO1: return CAN_SEVCON_TPDO1_DLC;
        case CAN_SEVCON_SEEN_TPDO2: return CAN_SEVCON_TPDO2_DLC;
        case CAN_SEVCON_SEEN_TPDO3: return CAN_SEVCON_TPDO3_DLC;
        default:                    return CAN_SEVCON_TPDO4_DLC;
    }
}

/* Seen-mask bit of a TPDO ID, 0 = not a TPDO of this inverter. */
static uint8_t prv_ui8_seen_bit(uint32_t ui32_id)
{
    switch (ui32_id) {
        case CAN_ID_SEVCON_TPDO1: return CAN_SEVCON_SEEN_TPDO1;
        case CAN_ID_SEVCON_TPDO2: return CAN_SEVCON_SEEN_TPDO2;
        case CAN_ID_SEVCON_TPDO3: return CAN_SEVCON_SEEN_TPDO3;
        case CAN_ID_SEVCON_TPDO4: return CAN_SEVCON_SEEN_TPDO4;
        default:                  return 0U;
    }
}

CanParseResult_t e_SevconParser_Apply(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc,
                                      AMS_Powertrain_Data_t *p_out)
{
    if ((p_data == NULL) || (p_out == NULL)) {
        return CAN_PARSE_INVALID_ARG;
    }
    const uint8_t ui8_seen_bit = prv_ui8_seen_bit(ui32_id);
    if (ui8_seen_bit == 0U) {
        return CAN_PARSE_UNKNOWN_ID;
    }
    if (ui8_dlc != prv_ui8_tpdo_dlc(ui8_seen_bit)) {
        return CAN_PARSE_BAD_DLC;
    }

    switch (ui8_seen_bit) {
        case CAN_SEVCON_SEEN_TPDO1: prv_parse_tpdo1(p_data, p_out); break;
        case CAN_SEVCON_SEEN_TPDO2: prv_parse_tpdo2(p_data, p_out); break;
        case CAN_SEVCON_SEEN_TPDO3: prv_parse_tpdo3(p_data, p_out); break;
        default:                    prv_parse_tpdo4(p_data, p_out); break;
    }
    p_out->ui8_tpdo_seen_mask |= ui8_seen_bit;
    return CAN_PARSE_OK;
}
