/**
 * @file    AMS_sensors.h
 * @brief   Lógica algorítmica de dominio para los sensores analógicos (ADC).
 *          Conversión de milivoltios a magnitudes físicas, independiente del Hardware.
 * @author  Eneko Juanena
 * @date    6 de Marzo de 2026
 */

#ifndef ALGORITHMS_SENSORS_H_
#define ALGORITHMS_SENSORS_H_

#include "AMS_DataTypes.h"

/* All functions are pure: factory ROM calibration values are passed in by
 * the caller (AMS_ADC_Task reads AMS_VREFINT_CAL_ADDR / TS_CAL1_ADDR /
 * TS_CAL2_ADDR), so nothing here touches hardware and all of it is
 * unit-tested on a host. */

/**
 * @brief  Actual ADC reference voltage (= VDDA on this board) from VREFINT.
 * @param  ui16_vrefint_raw  Live averaged VREFINT count (ADC1 CH17).
 * @param  ui16_vrefint_cal  Factory VREFINT count at 3.3 V (AMS_VREFINT_CAL_ADDR).
 * @retval mV (about 3300). VREFINT_CAL_MV if ui16_vrefint_raw is 0.
 */
uint32_t ui32_Sensors_CalcVddaMv(uint16_t ui16_vrefint_raw, uint16_t ui16_vrefint_cal);

/**
 * @brief  Raw 12-bit ADC count -> mV at the pin, using the actual reference.
 * @param  ui32_counts   Averaged count (0..4095).
 * @param  ui32_vdda_mV  From ui32_Sensors_CalcVddaMv().
 * @retval mV (truncated).
 */
uint32_t ui32_Sensors_CountsToMv(uint32_t ui32_counts, uint32_t ui32_vdda_mV);

/**
 * @brief  MCU die temperature from the internal sensor (two-point factory
 *         calibration at 30 °C and 110 °C). Die temperature, not ambient.
 * @param  ui16_ts_raw    Live averaged temperature-sensor count (ADC1 CH18).
 * @param  ui32_vdda_mV   From ui32_Sensors_CalcVddaMv(); 0 = no correction.
 * @param  ui16_ts_cal1   Factory count at 30 °C  (TS_CAL1_ADDR).
 * @param  ui16_ts_cal2   Factory count at 110 °C (TS_CAL2_ADDR).
 * @retval centi-°C (2547 = 25.47 °C). 3000 if the calibration is invalid
 *         (ts_cal2 <= ts_cal1).
 */
int32_t i32_Sensors_CalcMcuTempCc(uint16_t ui16_ts_raw,
                                  uint32_t ui32_vdda_mV,
                                  uint16_t ui16_ts_cal1,
                                  uint16_t ui16_ts_cal2);

/**
 * @brief  Pin millivolts -> vehicle signals: 12 V battery voltage (mV) and
 *         travel of both suspensions (tenths of mm).
 * @param  p_adc_data  Input, read only (uses the ui32_voltage_adc* fields).
 * @param  p_veh_data  Output, every field overwritten.
 */
void vd_Sensors_CalcVehicleSignals(const AMS_ADC_Data_t *p_adc_data, Vehicle_Data_t *p_veh_data);

#endif /* ALGORITHMS_SENSORS_H_ */
