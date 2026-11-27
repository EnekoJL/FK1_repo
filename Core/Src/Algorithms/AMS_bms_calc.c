/**
 * @file    AMS_bms_calc.c
 * @brief   See AMS_bms_calc.h. NO HAL or FreeRTOS calls in this file.
 */

#include "Algorithms/AMS_bms_calc.h"
#include "Algorithms/AMS_bms_safety_algorithms.h"
#include <stddef.h>

/** Aux code (100 uV/LSB) -> temperature in cC, sentinel kept exact. */
static int16_t prv_ntc_code_to_temp_cC(uint16_t ui16_code)
{
    float voltage = ui16_code * 0.0001f;
    float temp_C  = f_BmsSafety_NtcVoltageToTempC(voltage);
    /* Exact float comparison is safe here: f_BmsSafety_NtcVoltageToTempC()
     * returns the BMS_NTC_ERROR_SENTINEL_C literal unmodified on its error
     * paths. Mapped to the named int16 constant rather than trusting
     * temp_C * 100.0f to land exactly on -27315. */
    return (temp_C == BMS_NTC_ERROR_SENTINEL_C)
               ? BMS_NTC_ERROR_SENTINEL_cC
               : (int16_t)(temp_C * 100.0f);
}

static void prv_cells_to_mV(const AMS_BmsRawCodes_t *p_raw, AMS_BMS_Data_t *p_out)
{
    uint32_t ui32_pack_mV = 0u;

    for (uint8_t ic = 0u; ic < BMS_TOTAL_IC; ic++) {
        for (uint8_t c = 0u; c < BMS_CELLS_PER_IC; c++) {
            const uint16_t ui16_mV = (uint16_t)(p_raw->ui16_cell_codes[ic][c] / 10u); /* 100 uV -> mV */
            p_out->ui16_cell_mV[ic * BMS_CELLS_PER_IC + c] = ui16_mV;
            ui32_pack_mV += ui16_mV;
        }
    }
    p_out->ui32_pack_voltage_mV = ui32_pack_mV;
}

/** Each NTC goes where the role map says: pack array (table order),
 *  balancing-area field or critical-point field. */
static void prv_ntcs_by_role(const AMS_BmsRawCodes_t *p_raw, AMS_BMS_Data_t *p_out)
{
    const AMS_BmsNtcMapEntry_t *p_map = p_BmsConfig_GetNtcMap();
    uint8_t ui8_pack_slot = 0u;

    /* Testing_FK1: roles with no NTC in the map (the 2025 board has no
     * balance / critical NTC) read as "no data", never as 0 C. */
    p_out->i16_balance_ntc_cC  = BMS_NTC_ERROR_SENTINEL_cC;
    p_out->i16_critical_ntc_cC = BMS_NTC_ERROR_SENTINEL_cC;

    for (uint8_t i = 0u; i < BMS_NTC_TOTAL; i++) {
        const int16_t i16_cC = prv_ntc_code_to_temp_cC(p_raw->ui16_aux_codes[p_map[i].ui8_ic][p_map[i].ui8_aux_idx]);
        switch (p_map[i].e_role) {
            case BMS_NTC_ROLE_PACK:
                if (ui8_pack_slot < BMS_NTC_PACK_COUNT) {
                    p_out->i16_pack_ntc_cC[ui8_pack_slot++] = i16_cC;
                }
                break;
            case BMS_NTC_ROLE_BALANCE:
                p_out->i16_balance_ntc_cC = i16_cC;
                break;
            case BMS_NTC_ROLE_CRITICAL:
            default:
                p_out->i16_critical_ntc_cC = i16_cC;
                break;
        }
    }
}

void vd_BmsCalc_FromRawCodes(const AMS_BmsRawCodes_t *p_raw, AMS_BMS_Data_t *p_out)
{
    if (p_raw == NULL || p_out == NULL) {
        return;
    }
    prv_cells_to_mV(p_raw, p_out);
    prv_ntcs_by_role(p_raw, p_out);
}
