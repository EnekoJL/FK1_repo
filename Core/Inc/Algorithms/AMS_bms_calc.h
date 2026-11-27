/**
 * @file    AMS_bms_calc.h
 * @brief   Converts raw LTC6813 codes into an AMS_BMS_Data_t snapshot.
 *
 *          Pure domain logic — zero HAL/RTOS dependency, unit-tested on a
 *          host. AMS_bms_driver.c only moves bytes (SPI read of the raw
 *          codes); AMS_BMS_Task.c calls vd_BmsCalc_FromRawCodes() on them.
 *
 *          Fills: ui16_cell_mV[], ui32_pack_voltage_mV, i16_pack_ntc_cC[],
 *          i16_balance_ntc_cC, i16_critical_ntc_cC.
 *          Leaves untouched everything else (cell_stats, balance, faults,
 *          PEC count, current, SOC: not this module's job).
 */
#ifndef ALGORITHMS_BMS_CALC_H_
#define ALGORITHMS_BMS_CALC_H_

#include "AMS_DataStructs.h"
#include "AMS_BmsConfig.h"
#include <stdint.h>


/**
 * @brief Raw register codes, as read from each LTC6813.
 *        Cell codes: 100 uV per LSB. Aux codes: 100 uV per LSB.
 */
typedef struct {
    uint16_t ui16_cell_codes[BMS_TOTAL_IC][BMS_CELLS_PER_IC];
    uint16_t ui16_aux_codes[BMS_TOTAL_IC][BMS_AUX_CH_PER_IC];
} AMS_BmsRawCodes_t;

/**
 * @brief  Raw codes -> per-cell mV (flat index = ic * 14 + channel), pack
 *         voltage, and each NTC temperature (cC) placed by its role in the
 *         map of AMS_BmsConfig.h (p_BmsConfig_GetNtcMap): PACK entries fill
 *         i16_pack_ntc_cC[] in table order, BALANCE and CRITICAL fill their
 *         own fields. A broken/shorted NTC is stored as
 *         BMS_NTC_ERROR_SENTINEL_cC.
 *
 *         Does nothing if either pointer is NULL.
 */
void vd_BmsCalc_FromRawCodes(const AMS_BmsRawCodes_t *p_raw, AMS_BMS_Data_t *p_out);

#endif /* ALGORITHMS_BMS_CALC_H_ */
