/**
 * @file    AMS_bms_config.c
 * @brief   NTC role map of the 2025 BMS board (ProgramaAlcaniz_2025).
 *          See AMS_BmsConfig.h.
 *
 *          Confirm on the bike: warm each NTC and check that the matching
 *          tile moves on the BATTERY page. Constraints (checked by
 *          test_AMS_bms_config.c): valid IC / aux index, never Vref2
 *          (index 5), no input used twice.
 */

#include "AMS_BmsConfig.h"

static const AMS_BmsNtcMapEntry_t s_ntc_map[BMS_NTC_TOTAL] = {
    /* IC 0 only: GPIO1, GPIO2, GPIO6, GPIO7, GPIO8 (aux 5 = Vref2 is skipped) */
    { 0u, 0u, BMS_NTC_ROLE_PACK },
    { 0u, 1u, BMS_NTC_ROLE_PACK },
    { 0u, 6u, BMS_NTC_ROLE_PACK },
    { 0u, 7u, BMS_NTC_ROLE_PACK },
    { 0u, 8u, BMS_NTC_ROLE_PACK },
};

const AMS_BmsNtcMapEntry_t *p_BmsConfig_GetNtcMap(void)
{
    return s_ntc_map;
}
