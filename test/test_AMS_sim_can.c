/**
 * @file    test_AMS_sim_can.c
 * @brief   Unit tests for Algorithms/AMS_sim_can.c: every frame it builds is
 *          decoded by the REAL Sevcon / IVT-S parsers and must give the values
 *          back (up to the wire resolution).
 */

#include <string.h>
#include "unity.h"
#include "Algorithms/AMS_sim_can.h"
#include "Algorithms/AMS_sevcon_parser.h"
#include "Algorithms/AMS_ivt_parser.h"

TEST_SOURCE_FILE("Algorithms/AMS_sim_can.c")
TEST_SOURCE_FILE("Algorithms/AMS_sevcon_parser.c")
TEST_SOURCE_FILE("Algorithms/AMS_ivt_parser.c")

#define SIXTEENTH_mUNIT  63   /* 1/16 unit = 62.5 milli-units */

void setUp(void) {}
void tearDown(void) {}

static AMS_Powertrain_Data_t prv_sample(void)
{
    AMS_Powertrain_Data_t pt;
    (void)memset(&pt, 0, sizeof(pt));
    pt.i32_target_id_mA = -40000;
    pt.i32_target_iq_mA = 272727;
    pt.i32_id_mA        = -39950;
    pt.i32_iq_mA        = 250123;
    pt.i32_inverter_rpm = 5208;
    pt.i32_torque_demand_mNm = 60000;
    pt.i32_actual_torque_mNm = -12345;
    pt.ui32_battery_voltage_mV = 114820;
    pt.i32_motor_current_rms_mA = 250400;
    pt.i32_inverter_battery_current_mA = 301234;
    pt.i32_motor_temp_cC = 6249;
    pt.i32_ud_mV = -6250;
    pt.i32_uq_mV = 46872;
    pt.i16_throttle_percent_x10 = 731;
    pt.i32_heatsink_temp_cC = 7012;
    return pt;
}

static AMS_Powertrain_Data_t prv_round_trip(const AMS_Powertrain_Data_t *p_in)
{
    static const uint32_t aui32_ids[4] = { CAN_ID_SEVCON_TPDO1, CAN_ID_SEVCON_TPDO2,
                                           CAN_ID_SEVCON_TPDO3, CAN_ID_SEVCON_TPDO4 };
    AMS_Powertrain_Data_t out;
    (void)memset(&out, 0, sizeof(out));
    for (int i = 0; i < 4; i++) {
        static const uint8_t aui8_dlc[4] = { 8u, 8u, 8u, 7u };   /* TPDO4: 7 bytes on the Gen4 */
        uint8_t aui8_frame[8];
        TEST_ASSERT_EQUAL_UINT8(aui8_dlc[i], ui8_SimCan_EncodeSevcon(aui32_ids[i], p_in, aui8_frame));
        TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_SevconParser_Apply(aui32_ids[i], aui8_frame, aui8_dlc[i], &out));
    }
    return out;
}

void test_Sevcon_round_trip_through_the_real_parser(void)
{
    const AMS_Powertrain_Data_t in = prv_sample();
    const AMS_Powertrain_Data_t out = prv_round_trip(&in);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_target_id_mA, out.i32_target_id_mA);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_target_iq_mA, out.i32_target_iq_mA);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_id_mA, out.i32_id_mA);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_iq_mA, out.i32_iq_mA);
    TEST_ASSERT_EQUAL_INT32(in.i32_inverter_rpm, out.i32_inverter_rpm);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_torque_demand_mNm, out.i32_torque_demand_mNm);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_actual_torque_mNm, out.i32_actual_torque_mNm);
    TEST_ASSERT_UINT32_WITHIN(SIXTEENTH_mUNIT, in.ui32_battery_voltage_mV, out.ui32_battery_voltage_mV);
    TEST_ASSERT_INT32_WITHIN(500, in.i32_motor_current_rms_mA, out.i32_motor_current_rms_mA);   /* 1 A */
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_inverter_battery_current_mA, out.i32_inverter_battery_current_mA);
    TEST_ASSERT_INT32_WITHIN(50, in.i32_motor_temp_cC, out.i32_motor_temp_cC);                 /* 1 degC */
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_ud_mV, out.i32_ud_mV);
    TEST_ASSERT_INT32_WITHIN(SIXTEENTH_mUNIT, in.i32_uq_mV, out.i32_uq_mV);
    TEST_ASSERT_EQUAL_INT16(in.i16_throttle_percent_x10, out.i16_throttle_percent_x10);
    TEST_ASSERT_INT32_WITHIN(50, in.i32_heatsink_temp_cC, out.i32_heatsink_temp_cC);               /* int8, 1 degC */
    TEST_ASSERT_EQUAL_HEX8(0x0Fu, out.ui8_tpdo_seen_mask);
}

void test_Throttle_round_trips_exactly_over_the_whole_range(void)
{
    AMS_Powertrain_Data_t in = prv_sample();
    for (int16_t i16_x10 = -1000; i16_x10 <= 1000; i16_x10++) {
        in.i16_throttle_percent_x10 = i16_x10;
        uint8_t aui8_frame[8];
        AMS_Powertrain_Data_t out;
        (void)memset(&out, 0, sizeof(out));
        TEST_ASSERT_EQUAL_UINT8(7u, ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO4, &in, aui8_frame));
        TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_SevconParser_Apply(CAN_ID_SEVCON_TPDO4, aui8_frame, 7u, &out));
        TEST_ASSERT_EQUAL_INT16(i16_x10, out.i16_throttle_percent_x10);
    }
}

void test_Out_of_range_values_saturate_instead_of_wrapping(void)
{
    AMS_Powertrain_Data_t in = prv_sample();
    in.i32_iq_mA = 5000000;     /* 5000 A: beyond int16 * 1/16 A */
    in.i32_id_mA = -5000000;
    const AMS_Powertrain_Data_t out = prv_round_trip(&in);
    TEST_ASSERT_TRUE(out.i32_iq_mA > 2000000);
    TEST_ASSERT_TRUE(out.i32_id_mA < -2000000);
}

/* Heatsink on the wire: int8 whole degC, rounded, saturated at -128 / +127. */
void test_Heatsink_temp_is_int8_whole_degrees_rounded_and_saturated(void)
{
    AMS_Powertrain_Data_t in = prv_sample();
    uint8_t aui8_frame[8];

    in.i32_heatsink_temp_cC = 7051;     /* 70.51 C -> 71 */
    TEST_ASSERT_EQUAL_UINT8(7u, ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO4, &in, aui8_frame));
    TEST_ASSERT_EQUAL_HEX8(71u, aui8_frame[6]);

    in.i32_heatsink_temp_cC = -2000;    /* -20 C */
    (void)ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO4, &in, aui8_frame);
    TEST_ASSERT_EQUAL_HEX8(0xECu, aui8_frame[6]);

    in.i32_heatsink_temp_cC = 20000;    /* 200 C: beyond int8 */
    (void)ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO4, &in, aui8_frame);
    TEST_ASSERT_EQUAL_HEX8(0x7Fu, aui8_frame[6]);

    in.i32_heatsink_temp_cC = -20000;
    (void)ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO4, &in, aui8_frame);
    TEST_ASSERT_EQUAL_HEX8(0x80u, aui8_frame[6]);
}

void test_Unknown_id_or_null_writes_nothing(void)
{
    const AMS_Powertrain_Data_t in = prv_sample();
    uint8_t aui8_frame[8] = { 0xAAu, 0xAAu, 0xAAu, 0xAAu, 0xAAu, 0xAAu, 0xAAu, 0xAAu };
    TEST_ASSERT_EQUAL_UINT8(0u, ui8_SimCan_EncodeSevcon(0x521u, &in, aui8_frame));
    TEST_ASSERT_EQUAL_UINT8(0u, ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO1, NULL, aui8_frame));
    TEST_ASSERT_EQUAL_UINT8(0u, ui8_SimCan_EncodeSevcon(CAN_ID_SEVCON_TPDO1, &in, NULL));
    TEST_ASSERT_EACH_EQUAL_HEX8(0xAAu, aui8_frame, 8u);
}

void test_Ivt_frames_round_trip_through_the_real_parser(void)
{
    AMS_PackCurrent_Data_t state;
    (void)memset(&state, 0, sizeof(state));
    uint8_t aui8_frame[6];

    vd_SimCan_EncodeIvt(CAN_IVT_MUX_CURRENT, 5u, 0u, -301234, aui8_frame);
    TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_IvtParser_Apply(CAN_ID_IVT_RESULT_I, aui8_frame, 6u, &state));
    vd_SimCan_EncodeIvt(CAN_IVT_MUX_CURRENT, 6u, 0u, 1500, aui8_frame);
    TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_IvtParser_Apply(CAN_ID_IVT_RESULT_I, aui8_frame, 6u, &state));
    TEST_ASSERT_EQUAL_INT32(1500, state.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_UINT32(2u, state.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT32(0u, state.ui32_frames_lost);   /* consecutive counters */
    TEST_ASSERT_FALSE(state.b_result_invalid);

    vd_SimCan_EncodeIvt(CAN_IVT_MUX_TEMPERATURE, 0u, 0u, 287, aui8_frame);   /* 28.7 degC */
    TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_IvtParser_Apply(CAN_ID_IVT_RESULT_T, aui8_frame, 6u, &state));
    TEST_ASSERT_EQUAL_INT16(2870, state.i16_sensor_temp_cC);

    vd_SimCan_EncodeIvt(CAN_IVT_MUX_CHARGE, 0u, 0u, -98765, aui8_frame);
    TEST_ASSERT_EQUAL_INT(CAN_PARSE_OK, e_IvtParser_Apply(CAN_ID_IVT_RESULT_AS, aui8_frame, 6u, &state));
    TEST_ASSERT_EQUAL_INT32(-98765, state.i32_charge_As);
    TEST_ASSERT_EQUAL_HEX8(0x07u, state.ui8_results_seen_mask);
}

void test_Ivt_state_bits_and_counter_wrap(void)
{
    uint8_t aui8_frame[6];
    vd_SimCan_EncodeIvt(CAN_IVT_MUX_CURRENT, 0x1Fu, CAN_IVT_STATE_RESULT_INVALID, 0, aui8_frame);
    TEST_ASSERT_EQUAL_HEX8(0x2Fu, aui8_frame[1]);   /* state 0x2 << 4 | counter 0xF */
    vd_SimCan_EncodeIvt(CAN_IVT_MUX_CURRENT, 0u, 0u, 0, NULL);   /* NULL: no crash */
}
