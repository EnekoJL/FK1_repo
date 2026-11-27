/**
 * @file    test_AMS_bms_config.c
 * @brief   Sanity checks of the BMS configuration: the NTC role map is
 *          consistent (counts per role, valid inputs, no Vref2, no input
 *          used twice) and the derived pack figures match the datasheet.
 *          Testing_FK1: map of the 2025 BMS board (5 pack NTCs on IC 0,
 *          GPIO1, 2, 6, 7, 8); these tests keep any edit valid.
 */

#include "unity.h"
#include "AMS_BmsConfig.h"

TEST_SOURCE_FILE("Algorithms/AMS_bms_config.c")

void setUp(void) {}
void tearDown(void) {}

void test_Ntc_map_has_5_pack_and_no_balance_or_critical(void)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    unsigned pack = 0, balance = 0, critical = 0;
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        switch (p_map[i].e_role) {
            case BMS_NTC_ROLE_PACK:     pack++;     break;
            case BMS_NTC_ROLE_BALANCE:  balance++;  break;
            case BMS_NTC_ROLE_CRITICAL: critical++; break;
            default: TEST_FAIL_MESSAGE("unknown role"); break;
        }
    }
    TEST_ASSERT_EQUAL_UINT(5u, BMS_NTC_PACK_COUNT);
    TEST_ASSERT_EQUAL_UINT(BMS_NTC_PACK_COUNT, pack);
    TEST_ASSERT_EQUAL_UINT(0u, balance);
    TEST_ASSERT_EQUAL_UINT(0u, critical);
}

/* 2025 wiring: IC 0, GPIO1, GPIO2, GPIO6, GPIO7, GPIO8 = aux 0, 1, 6, 7, 8.
 * (The 2025 code read {0,1,5,6,7}: aux 5 is Vref2, fixed to GPIO8.) */
void test_Ntc_map_is_the_2025_board_wiring(void)
{
    static const uint8_t EXPECTED_AUX[5] = {0u, 1u, 6u, 7u, 8u};
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        TEST_ASSERT_EQUAL_UINT8(0u, p_map[i].ui8_ic);
        TEST_ASSERT_EQUAL_UINT8(EXPECTED_AUX[i], p_map[i].ui8_aux_idx);
    }
}

void test_Safety_limits_are_the_2025_values(void)
{
    TEST_ASSERT_EQUAL_UINT(2700u, BMS_SAFETY_CELL_UV_mV);
    TEST_ASSERT_EQUAL_UINT(4300u, BMS_SAFETY_CELL_OV_mV);
    TEST_ASSERT_EQUAL_INT(6000, BMS_SAFETY_CELL_OT_cC);
    TEST_ASSERT_EQUAL_UINT(8000u, BMS_SAFETY_VOLTAGE_TRIP_MS);
    TEST_ASSERT_EQUAL_UINT(20000u, BMS_SAFETY_TEMP_TRIP_MS);
}

void test_Ntc_map_uses_valid_inputs_never_vref2(void)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        TEST_ASSERT_TRUE(p_map[i].ui8_ic < BMS_TOTAL_IC);
        TEST_ASSERT_TRUE(p_map[i].ui8_aux_idx < BMS_AUX_CH_PER_IC);
        TEST_ASSERT_NOT_EQUAL(BMS_AUX_VREF2_IDX, p_map[i].ui8_aux_idx);
    }
}

void test_Ntc_map_uses_each_input_once(void)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        for (unsigned j = i + 1u; j < BMS_NTC_TOTAL; j++) {
            TEST_ASSERT_FALSE(p_map[i].ui8_ic == p_map[j].ui8_ic &&
                              p_map[i].ui8_aux_idx == p_map[j].ui8_aux_idx);
        }
    }
}

void test_Pack_figures_match_28s16p_of_bak_50d2(void)
{
    TEST_ASSERT_EQUAL_UINT(28u, BMS_SERIES_CELLS);
    TEST_ASSERT_EQUAL_UINT(80000u, BMS_PACK_TYPICAL_CAPACITY_mAh);
    TEST_ASSERT_EQUAL_UINT(79200u, BMS_PACK_RATED_CAPACITY_mAh);
    TEST_ASSERT_TRUE(BMS_CELL_END_OF_DISCHARGE_mV < BMS_CELL_CHARGE_LIMIT_mV);
    TEST_ASSERT_TRUE(BMS_CELL_CHARGE_LIMIT_mV < BMS_CELL_ABS_MAX_mV);
    TEST_ASSERT_TRUE(BMS_CELL_ABS_MIN_mV < BMS_CELL_END_OF_DISCHARGE_mV);
}
