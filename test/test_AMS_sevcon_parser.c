/**
 * @file    test_AMS_sevcon_parser.c
 * @brief   Unit tests for pure Algorithms/AMS_sevcon_parser.c (Sevcon Gen4 TPDO1..4).
 */

#include "unity.h"
#include "Algorithms/AMS_sevcon_parser.h"
#include <string.h>

TEST_SOURCE_FILE("Algorithms/AMS_sevcon_parser.c")

void setUp(void) {}
void tearDown(void) {}

static void prv_put_le16(uint8_t *p_buf, int16_t i16_val)
{
    const uint16_t ui16_raw = (uint16_t)i16_val;
    p_buf[0] = (uint8_t)(ui16_raw & 0xFFU);
    p_buf[1] = (uint8_t)((ui16_raw >> 8U) & 0xFFU);
}

static void prv_put_le_u16(uint8_t *p_buf, uint16_t ui16_val)
{
    p_buf[0] = (uint8_t)(ui16_val & 0xFFU);
    p_buf[1] = (uint8_t)((ui16_val >> 8U) & 0xFFU);
}

static void prv_put_le32(uint8_t *p_buf, int32_t i32_val)
{
    const uint32_t ui32_raw = (uint32_t)i32_val;
    p_buf[0] = (uint8_t)(ui32_raw & 0xFFU);
    p_buf[1] = (uint8_t)((ui32_raw >> 8U) & 0xFFU);
    p_buf[2] = (uint8_t)((ui32_raw >> 16U) & 0xFFU);
    p_buf[3] = (uint8_t)((ui32_raw >> 24U) & 0xFFU);
}

/* =========================================================================
 * TPDO1 (0x181): Target Id, Target Iq, Id, Iq (int16, scale 0.0625 A -> mA)
 * ========================================================================= */

void test_Tpdo1_decodes_positive_and_negative_dq_currents(void)
{
    uint8_t aui8_data[8] = {0};
    prv_put_le16(&aui8_data[0], 160);    /* +10.000 A = +10000 mA */
    prv_put_le16(&aui8_data[2], -320);   /* -20.000 A = -20000 mA */
    prv_put_le16(&aui8_data[4], 1);      /* +0.0625 A -> 62 mA */
    prv_put_le16(&aui8_data[6], -1);     /* -0.0625 A -> -62 mA */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(10000, pt.i32_target_id_mA);
    TEST_ASSERT_EQUAL_INT32(-20000, pt.i32_target_iq_mA);
    TEST_ASSERT_EQUAL_INT32(62, pt.i32_id_mA);
    TEST_ASSERT_EQUAL_INT32(-62, pt.i32_iq_mA);
}

void test_Tpdo1_int16_limits_do_not_overflow(void)
{
    uint8_t aui8_data[8] = {0};
    prv_put_le16(&aui8_data[0], INT16_MAX);  /* 32767 * 125 / 2 = 2047937 mA */
    prv_put_le16(&aui8_data[2], INT16_MIN);  /* -32768 * 125 / 2 = -2048000 mA */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(2047937, pt.i32_target_id_mA);
    TEST_ASSERT_EQUAL_INT32(-2048000, pt.i32_target_iq_mA);
}

/* =========================================================================
 * TPDO2 (0x281): Velocity (int32 RPM), Torque demand & Actual torque (mNm)
 * ========================================================================= */

void test_Tpdo2_decodes_32bit_rpm_and_signed_torque(void)
{
    uint8_t aui8_data[8] = {0};
    prv_put_le32(&aui8_data[0], 100000);  /* beyond int16 range to prove 32-bit decode */
    prv_put_le16(&aui8_data[4], 800);     /* 50.000 Nm = 50000 mNm */
    prv_put_le16(&aui8_data[6], -240);    /* -15.000 Nm = -15000 mNm (regen) */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO2, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(100000, pt.i32_inverter_rpm);
    TEST_ASSERT_EQUAL_INT32(50000, pt.i32_torque_demand_mNm);
    TEST_ASSERT_EQUAL_INT32(-15000, pt.i32_actual_torque_mNm);
}

void test_Tpdo2_decodes_negative_rpm(void)
{
    uint8_t aui8_data[8] = {0};
    prv_put_le32(&aui8_data[0], -4500);

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO2, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(-4500, pt.i32_inverter_rpm);
}

/* =========================================================================
 * TPDO3 (0x381): Battery V (uint16), Motor I RMS (1 A), Batt I (0.0625 A),
 *                Motor temp (1 C)
 * ========================================================================= */

void test_Tpdo3_decodes_unsigned_voltage_above_int16_max_and_signed_currents_temp(void)
{
    uint8_t aui8_data[8] = {0};
    /* 40000 * 0.0625 V = 2500.000 V (MSB set -> proves uint16, not int16) */
    prv_put_le_u16(&aui8_data[0], 40000U);
    prv_put_le16(&aui8_data[2], -120);    /* -120 A RMS -> -120000 mA */
    prv_put_le16(&aui8_data[4], 1600);    /* +100.000 A -> +100000 mA */
    prv_put_le16(&aui8_data[6], 85);      /* 85 C -> 8500 cC */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO3, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_UINT32(2500000U, pt.ui32_battery_voltage_mV);
    TEST_ASSERT_EQUAL_INT32(-120000, pt.i32_motor_current_rms_mA);
    TEST_ASSERT_EQUAL_INT32(100000, pt.i32_inverter_battery_current_mA);
    TEST_ASSERT_EQUAL_INT32(8500, pt.i32_motor_temp_cC);
}

void test_Tpdo3_decodes_negative_temp_and_regen_battery_current(void)
{
    uint8_t aui8_data[8] = {0};
    prv_put_le_u16(&aui8_data[0], 1600U); /* 100.000 V */
    prv_put_le16(&aui8_data[2], 0);
    prv_put_le16(&aui8_data[4], -400);    /* -25.000 A */
    prv_put_le16(&aui8_data[6], -15);     /* -15 C -> -1500 cC */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO3, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_UINT32(100000U, pt.ui32_battery_voltage_mV);
    TEST_ASSERT_EQUAL_INT32(-25000, pt.i32_inverter_battery_current_mA);
    TEST_ASSERT_EQUAL_INT32(-1500, pt.i32_motor_temp_cC);
}

/* =========================================================================
 * TPDO4 (0x481, 7 bytes): Ud, Uq (0.0625 V), Throttle (Q15 [-1,1]),
 *                         Heatsink temp (int8, 1 C)
 * ========================================================================= */

void test_Tpdo4_decodes_dq_voltages_throttle_and_heatsink_temp(void)
{
    /* Same golden frame as tools/SEVCON_CAN_emulator tests/test_tpdo_codec.py:
     * Ud -160 -> -10 V | Uq 640 -> +40 V | throttle 32767 -> +100.0 % | 0x64 = 100 C */
    const uint8_t aui8_data[7] = {0x60U, 0xFFU, 0x80U, 0x02U, 0xFFU, 0x7FU, 0x64U};

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT32(-10000, pt.i32_ud_mV);
    TEST_ASSERT_EQUAL_INT32(40000, pt.i32_uq_mV);
    TEST_ASSERT_EQUAL_INT16(1000, pt.i16_throttle_percent_x10);
    TEST_ASSERT_EQUAL_INT32(10000, pt.i32_heatsink_temp_cC);
}

/* Frame captured on the real Gen4 at rest (bench 2026-12-03, 18 C ambient). */
void test_Tpdo4_bench_frame_of_the_real_inverter(void)
{
    const uint8_t aui8_data[7] = {0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x12U};

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT32(0, pt.i32_ud_mV);
    TEST_ASSERT_EQUAL_INT32(0, pt.i32_uq_mV);
    TEST_ASSERT_EQUAL_INT16(0, pt.i16_throttle_percent_x10);
    TEST_ASSERT_EQUAL_INT32(1800, pt.i32_heatsink_temp_cC);
    TEST_ASSERT_EQUAL_HEX8(CAN_SEVCON_SEEN_TPDO4, pt.ui8_tpdo_seen_mask);
}

void test_Tpdo4_decodes_negative_throttle_and_negative_heatsink_temp(void)
{
    uint8_t aui8_data[7] = {0};
    prv_put_le16(&aui8_data[4], INT16_MIN); /* -32768 * 1000 / 32767 == -1000 */
    aui8_data[6] = 0xECU;                   /* int8 -20 C -> -2000 cC */

    AMS_Powertrain_Data_t pt = {0};
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT16(-1000, pt.i16_throttle_percent_x10);
    TEST_ASSERT_EQUAL_INT32(-2000, pt.i32_heatsink_temp_cC);
}

void test_Tpdo4_heatsink_temp_int8_limits(void)
{
    uint8_t aui8_data[7] = {0};
    AMS_Powertrain_Data_t pt = {0};

    aui8_data[6] = 0x7FU;                    /* +127 C */
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT32(12700, pt.i32_heatsink_temp_cC);

    aui8_data[6] = 0x80U;                    /* -128 C: MSB set -> signed, not 128 */
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT32(-12800, pt.i32_heatsink_temp_cC);

    aui8_data[6] = 0xFFU;                    /* -1 C */
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_INT32(-100, pt.i32_heatsink_temp_cC);
}

/* A TPDO4 of any other length is another mapping (e.g. the old int16 heatsink
 * draft with 8 bytes): rejected, never decoded with the wrong layout. */
void test_Tpdo4_rejects_any_length_but_7(void)
{
    const uint8_t aui8_data[8] = {0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U, 0x11U};
    AMS_Powertrain_Data_t pt = {0};

    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 6U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 0U, &pt));
    TEST_ASSERT_EQUAL_INT32(0, pt.i32_ud_mV);
    TEST_ASSERT_EQUAL_INT32(0, pt.i32_heatsink_temp_cC);
    TEST_ASSERT_EQUAL_HEX8(0x00U, pt.ui8_tpdo_seen_mask);
}

/* =========================================================================
 * Accumulation across TPDOs + rejection guards (NULL, short DLC, unknown ID)
 * ========================================================================= */

void test_ParseFrame_preserves_fields_from_other_tpdos(void)
{
    uint8_t aui8_data[8] = {0};
    AMS_Powertrain_Data_t pt = {0};

    prv_put_le32(&aui8_data[0], 7200);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO2, aui8_data, 8U, &pt));

    (void)memset(aui8_data, 0, sizeof(aui8_data));
    prv_put_le_u16(&aui8_data[0], 1600U);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO3, aui8_data, 8U, &pt));

    TEST_ASSERT_EQUAL_INT32(7200, pt.i32_inverter_rpm);
    TEST_ASSERT_EQUAL_UINT32(100000U, pt.ui32_battery_voltage_mV);
}

void test_Apply_rejects_each_failure_with_its_reason_and_keeps_the_output(void)
{
    uint8_t aui8_data[8] = {0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};
    AMS_Powertrain_Data_t pt = {0};
    pt.i32_inverter_rpm = 1234;

    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, NULL, 8U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_INVALID_ARG, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, aui8_data, 8U, NULL));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_SevconParser_Apply(CAN_ID_SEVCON_TPDO2, aui8_data, 0U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_BAD_DLC,     e_SevconParser_Apply(CAN_ID_SEVCON_TPDO3, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_UNKNOWN_ID,  e_SevconParser_Apply(0x580U, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_UNKNOWN_ID,  e_SevconParser_Apply(0x521U, aui8_data, 6U, &pt));

    TEST_ASSERT_EQUAL_INT32(1234, pt.i32_inverter_rpm);
    TEST_ASSERT_EQUAL_INT32(0, pt.i32_target_id_mA);
    TEST_ASSERT_EQUAL_HEX8(0x00U, pt.ui8_tpdo_seen_mask);
}

void test_Seen_mask_marks_each_tpdo_that_arrived(void)
{
    const uint8_t aui8_data[8] = {0};
    AMS_Powertrain_Data_t pt = {0};

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO3, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_HEX8(0x04U, pt.ui8_tpdo_seen_mask);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO1, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_data, 7U, &pt));
    TEST_ASSERT_EQUAL_HEX8(0x0DU, pt.ui8_tpdo_seen_mask);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO2, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_HEX8(0x0FU, pt.ui8_tpdo_seen_mask);
}

/* Literal wire bytes (not built with the helpers): pins the byte order. */
void test_Literal_tpdo3_frame_decodes_every_field(void)
{
    /* 0x0640 = 1600 -> 100 V | 0x000A = 10 A RMS | 0xFFF0 = -16 -> -1 A | 0x0019 = 25 degC */
    const uint8_t aui8_data[8] = {0x40U, 0x06U, 0x0AU, 0x00U, 0xF0U, 0xFFU, 0x19U, 0x00U};
    AMS_Powertrain_Data_t pt = {0};

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(0x381U, aui8_data, 8U, &pt));
    TEST_ASSERT_EQUAL_UINT32(100000U, pt.ui32_battery_voltage_mV);
    TEST_ASSERT_EQUAL_INT32(10000, pt.i32_motor_current_rms_mA);
    TEST_ASSERT_EQUAL_INT32(-1000, pt.i32_inverter_battery_current_mA);
    TEST_ASSERT_EQUAL_INT32(2500, pt.i32_motor_temp_cC);
}

void test_Literal_tpdo2_frame_with_max_and_min_int32_rpm(void)
{
    const uint8_t aui8_max[8] = {0xFFU, 0xFFU, 0xFFU, 0x7FU, 0x00U, 0x00U, 0x00U, 0x00U};
    const uint8_t aui8_min[8] = {0x00U, 0x00U, 0x00U, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U};
    AMS_Powertrain_Data_t pt = {0};

    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(0x281U, aui8_max, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, pt.i32_inverter_rpm);
    TEST_ASSERT_EQUAL(CAN_PARSE_OK, e_SevconParser_Apply(0x281U, aui8_min, 8U, &pt));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, pt.i32_inverter_rpm);
}
