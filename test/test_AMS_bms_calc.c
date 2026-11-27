/**
 * @file    test_AMS_bms_calc.c
 * @brief   Unit tests for Algorithms/AMS_bms_calc.c — pure, no mocks.
 *          The NTC curve itself is tested in test_AMS_bms_safety_algorithms.c;
 *          here only the mapping (which channel lands where) is checked.
 *          NTC tests walk the role map (AMS_BmsConfig.h) instead of
 *          hard-coding it, so they stay valid when the provisional map changes.
 */

#include "unity.h"
#include "Algorithms/AMS_bms_calc.h"
#include "Algorithms/AMS_bms_safety_algorithms.h"

TEST_SOURCE_FILE("Algorithms/AMS_bms_calc.c")
TEST_SOURCE_FILE("Algorithms/AMS_bms_safety_algorithms.c")
TEST_SOURCE_FILE("Algorithms/AMS_bms_config.c")

/* 1.5 V on a 10k pull-up to 3.0 V = 10k NTC: a valid mid-range reading. */
#define AUX_CODE_MID  15000u

static AMS_BmsRawCodes_t s_raw;
static AMS_BMS_Data_t    s_out;

void setUp(void)
{
    for (unsigned ic = 0; ic < BMS_TOTAL_IC; ic++) {
        for (unsigned c = 0; c < BMS_CELLS_PER_IC; c++) {
            s_raw.ui16_cell_codes[ic][c] = 37000u;          /* 3700 mV */
        }
        for (unsigned g = 0; g < BMS_AUX_CH_PER_IC; g++) {
            s_raw.ui16_aux_codes[ic][g] = AUX_CODE_MID;
        }
    }
    s_out = (AMS_BMS_Data_t){0};
}

void tearDown(void) {}

void test_Cell_codes_become_mV_and_pack_sum(void)
{
    s_raw.ui16_cell_codes[0][0] = 41239u;   /* 4123.9 mV truncates to 4123 */

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    TEST_ASSERT_EQUAL_UINT16(4123, s_out.ui16_cell_mV[0]);
    TEST_ASSERT_EQUAL_UINT16(3700, s_out.ui16_cell_mV[BMS_TOTAL_CELLS - 1]);
    TEST_ASSERT_EQUAL_UINT32(4123u + 3700u * (BMS_TOTAL_CELLS - 1), s_out.ui32_pack_voltage_mV);
}

void test_Second_ic_cells_follow_the_first_in_flat_order(void)
{
    s_raw.ui16_cell_codes[1][0] = 30000u;   /* first cell of IC 1 */

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    TEST_ASSERT_EQUAL_UINT16(3000, s_out.ui16_cell_mV[BMS_CELLS_PER_IC]);
}

static int16_t prv_expected_cC(uint16_t ui16_code)
{
    return (int16_t)(f_BmsSafety_NtcVoltageToTempC(ui16_code * 0.0001f) * 100.0f);
}

/* Every mapped input gets its own voltage; each must land in the field its
 * role says (pack slots in table order, balance, critical). */
void test_Ntcs_land_where_the_role_map_says(void)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        s_raw.ui16_aux_codes[p_map[i].ui8_ic][p_map[i].ui8_aux_idx] = (uint16_t)(9000u + 1000u * i);
    }

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    unsigned pack_slot = 0;
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {
        const int16_t expected = prv_expected_cC((uint16_t)(9000u + 1000u * i));
        switch (p_map[i].e_role) {
            case BMS_NTC_ROLE_PACK:
                TEST_ASSERT_EQUAL_INT16(expected, s_out.i16_pack_ntc_cC[pack_slot++]);
                break;
            case BMS_NTC_ROLE_BALANCE:
                TEST_ASSERT_EQUAL_INT16(expected, s_out.i16_balance_ntc_cC);
                break;
            default:
                TEST_ASSERT_EQUAL_INT16(expected, s_out.i16_critical_ntc_cC);
                break;
        }
    }
    TEST_ASSERT_EQUAL_UINT(BMS_NTC_PACK_COUNT, pack_slot);
}

/* Vref2 and inputs not in the map are never read: putting a "broken" 0 V
 * there must not show up anywhere. */
void test_Vref2_and_unmapped_inputs_are_ignored(void)
{
    for (unsigned ic = 0; ic < BMS_TOTAL_IC; ic++) {
        for (unsigned g = 0; g < BMS_AUX_CH_PER_IC; g++) {
            s_raw.ui16_aux_codes[ic][g] = 0u;   /* broken everywhere ... */
        }
    }
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    for (unsigned i = 0; i < BMS_NTC_TOTAL; i++) {   /* ... except mapped inputs */
        s_raw.ui16_aux_codes[p_map[i].ui8_ic][p_map[i].ui8_aux_idx] = AUX_CODE_MID;
    }

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    for (unsigned i = 0; i < BMS_NTC_PACK_COUNT; i++) {
        TEST_ASSERT_NOT_EQUAL(BMS_NTC_ERROR_SENTINEL_cC, s_out.i16_pack_ntc_cC[i]);
    }
    /* Testing_FK1: the 2025 board has no balance / critical NTC -> "no data" */
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, s_out.i16_balance_ntc_cC);
    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, s_out.i16_critical_ntc_cC);
}

void test_Broken_ntc_is_stored_as_sentinel(void)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    unsigned first_pack = 0;
    while (p_map[first_pack].e_role != BMS_NTC_ROLE_PACK) { first_pack++; }
    s_raw.ui16_aux_codes[p_map[first_pack].ui8_ic][p_map[first_pack].ui8_aux_idx] = 0u;   /* shorted: 0 V */

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    TEST_ASSERT_EQUAL_INT16(BMS_NTC_ERROR_SENTINEL_cC, s_out.i16_pack_ntc_cC[0]);
    TEST_ASSERT_EQUAL_INT16(prv_expected_cC(AUX_CODE_MID), s_out.i16_pack_ntc_cC[1]);
}

void test_Fields_outside_its_job_are_untouched(void)
{
    s_out.i32_pack_current_mA = -1234;
    s_out.ui16_soc_percent_x10 = 555;
    s_out.ui32_fault_flags    = 0xA5u;
    s_out.ui16_pec_errors     = 7u;
    s_out.cell_stats.ui16_mean_mV        = 11u;
    s_out.balance.ui32_discharge_mask    = 0x3u;

    vd_BmsCalc_FromRawCodes(&s_raw, &s_out);

    TEST_ASSERT_EQUAL_UINT16(7u,  s_out.ui16_pec_errors);
    TEST_ASSERT_EQUAL_UINT16(11u, s_out.cell_stats.ui16_mean_mV);
    TEST_ASSERT_EQUAL_HEX32(0x3u, s_out.balance.ui32_discharge_mask);

    TEST_ASSERT_EQUAL_INT32(-1234, s_out.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_UINT16(555,  s_out.ui16_soc_percent_x10);
    TEST_ASSERT_EQUAL_HEX32(0xA5u, s_out.ui32_fault_flags);
}

void test_Null_arguments_do_nothing(void)
{
    s_out.ui32_pack_voltage_mV = 42u;
    vd_BmsCalc_FromRawCodes(NULL, &s_out);
    vd_BmsCalc_FromRawCodes(&s_raw, NULL);
    TEST_ASSERT_EQUAL_UINT32(42u, s_out.ui32_pack_voltage_mV);
}
