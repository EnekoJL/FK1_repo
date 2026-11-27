/**
 * @file    Algorithms_Sensors.c
 * @brief   Domain-layer algorithms for analog sensor processing.
 *
 *          Three independent conversions, called in this order by
 *          AMS_ADC_Task:
 *            1. ui32_Sensors_CalcVddaMv()    VREFINT -> actual ADC reference (mV)
 *            2. ui32_Sensors_CountsToMv()    raw counts -> mV at the pin
 *            3. i32_Sensors_CalcMcuTempCc()  internal sensor -> MCU temp (cC)
 *
 *          vd_Sensors_CalcVehicleSignals(): converts millivolts to physical
 *          units (12 V battery voltage, suspension travel).
 *
 *          NO HAL or FreeRTOS calls allowed in this file. Factory ROM
 *          calibration values are passed in as parameters by the caller,
 *          not read directly here — keeps this file pure and host-testable.
 * @author  Eneko Juanena
 * @date    6 de Marzo de 2026
 */

#include "Algorithms/AMS_sensors.h"
#include "AMS_DataTypes.h"
#include <stddef.h>
#include <stdint.h>

uint32_t ui32_Sensors_CalcVddaMv(uint16_t ui16_vrefint_raw, uint16_t ui16_vrefint_cal)
{
    /* The 32F469IDISCOVERY has no stable external Vref: VREF+ is tied to
     * VDD_MCU through a ferrite bead, so the ADC reference moves with the
     * supply. The internal VREFINT channel lets us correct for this.
     *
     * Formula (RM0386 §13.10):
     *   V_DDA_actual_mV = VREFINT_CAL_MV * VREFINT_CAL / VREFINT_DATA
     *
     *   VREFINT_CAL  : factory 12-bit count stored in ROM at 3.3 V — passed
     *                  in by the caller (read from AMS_VREFINT_CAL_ADDR), so
     *                  this stays pure and host-testable.
     *   VREFINT_DATA : live averaged count (ADC1 CH17, Rank 3). */
    if (ui16_vrefint_raw == 0u) {
        /* Guard: channel not yet populated — fall back to nominal supply */
        return VREFINT_CAL_MV;
    }
    return ((uint32_t)VREFINT_CAL_MV * (uint32_t)ui16_vrefint_cal) / (uint32_t)ui16_vrefint_raw;
}

uint32_t ui32_Sensors_CountsToMv(uint32_t ui32_counts, uint32_t ui32_vdda_mV)
{
    /* V_mV = counts * V_DDA_actual_mV / 4095 */
    return (ui32_counts * ui32_vdda_mV) / ADC_MAX_COUNT;
}

int32_t i32_Sensors_CalcMcuTempCc(uint16_t ui16_ts_raw,
                                  uint32_t ui32_vdda_mV,
                                  uint16_t ui16_ts_cal1,
                                  uint16_t ui16_ts_cal2)
{
    /* The reading is first scaled to the factory reference (3.3 V) so it
     * is comparable with the ROM calibration data:
     *   TS_scaled = TS_raw * VREFINT_CAL_MV / V_DDA_actual_mV
     * then linear interpolation between the two calibration points:
     *   T_cC = (TS_scaled - TS_CAL1) * (110 - 30) * 100 / (TS_CAL2 - TS_CAL1)
     *          + 30 * 100
     * Result in centi-degrees Celsius, no floating point.
     * ui16_ts_cal1 / ui16_ts_cal2: factory ROM values (TS_CAL1_ADDR /
     * TS_CAL2_ADDR), passed in by the caller. */
    uint32_t ui32_ts_scaled;
    if (ui32_vdda_mV == 0u) {
        ui32_ts_scaled = (uint32_t)ui16_ts_raw;  /* fallback: no correction */
    } else {
        ui32_ts_scaled = ((uint32_t)ui16_ts_raw * (uint32_t)VREFINT_CAL_MV) / ui32_vdda_mV;
    }

    const int32_t i32_cal_span_cC = (int32_t)(TS_CAL2_TEMP_C - TS_CAL1_TEMP_C) * 100;
    const int32_t i32_count_span  = (int32_t)ui16_ts_cal2 - (int32_t)ui16_ts_cal1;

    if (i32_count_span <= 0) {
        /* Guard: invalid ROM calibration data */
        return (int32_t)TS_CAL1_TEMP_C * 100;
    }
    return (((int32_t)ui32_ts_scaled - (int32_t)ui16_ts_cal1) * i32_cal_span_cC) / i32_count_span
           + ((int32_t)TS_CAL1_TEMP_C * 100);
}

/** Pot voltage at the ADC pin -> travel in tenths of mm.
 *  1. Undo the 3k6 / 10k divider: sensor mV = pin mV * 136 / 100.
 *  2. AiM ECLIPSE output: 500 mV = 0 travel, 4500 mV = full travel.
 *  Clamped to 0 .. full range (below 500 mV / above 4500 mV). */
static uint32_t prv_ui32_pot_travel_dmm(uint32_t ui32_pin_mV, uint32_t ui32_range_mm)
{
    const uint32_t ui32_sensor_mV = (ui32_pin_mV * POT_DIVIDER_NUM) / POT_DIVIDER_DEN;
    if (ui32_sensor_mV <= POT_SIGNAL_ZERO_MV) {
        return 0u;
    }
    if (ui32_sensor_mV >= POT_SIGNAL_FULL_MV) {
        return ui32_range_mm * 10u;
    }
    return ((ui32_sensor_mV - POT_SIGNAL_ZERO_MV) * ui32_range_mm * 10u)
           / (POT_SIGNAL_FULL_MV - POT_SIGNAL_ZERO_MV);
}

void vd_Sensors_CalcVehicleSignals(const AMS_ADC_Data_t *p_adc_data, Vehicle_Data_t *p_veh_data)
{
    if (p_adc_data == NULL || p_veh_data == NULL) return;

    /* 12 V battery (divider (10K + 2.7K) / 2.7K = 127 / 27) */
    p_veh_data->ui32_battery_12v_mV = (p_adc_data->ui32_voltage_adc1_mV * 127u) / 27u;

    /* Suspension 1: 150 mm range. Suspension 2: 50 mm range. */
    p_veh_data->ui32_susp_travel_1_dmm = prv_ui32_pot_travel_dmm(p_adc_data->ui32_voltage_adc2_ch1_mV, POT_SUSP_1_RANGE_MM);
    p_veh_data->ui32_susp_travel_2_dmm = prv_ui32_pot_travel_dmm(p_adc_data->ui32_voltage_adc2_ch2_mV, POT_SUSP_2_RANGE_MM);
}
