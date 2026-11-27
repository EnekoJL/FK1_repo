/**
 * @file    AMS_bms_safety_algorithms.h
 * @brief   Pure battery-pack safety math: NTC voltage->temperature lookup,
 *          and per-cell under/over-voltage detection with debounce.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency, same
 *          shape as the other Algorithms modules. Ported from
 *          Test_4_09_2025/.../spi_stm32f4.c (calculate_temperature_lookup(),
 *          safety_BMS()), which mixed this math directly into the task loop
 *          together with HAL_GPIO_WritePin() calls and printf() — split out
 *          here so it's testable on host and reusable without either.
 *
 *          Single responsibility: this file only answers "is a cell voltage
 *          out of range" and "what temperature does this NTC reading mean."
 *          It knows nothing about SPI, the LTC6813, or the Broker — see
 *          Drivers_Custom/AMS_bms_driver.c for the hardware side and
 *          Middleware/AMS_BMS_Task.c for where these two meet.
 */
#ifndef ALGORITHMS_BMS_SAFETY_ALGORITHMS_H_
#define ALGORITHMS_BMS_SAFETY_ALGORITHMS_H_

#include <stdint.h>
#include <stdbool.h>
#include "AMS_BmsConfig.h"

/** @brief Per-cell voltage thresholds of the BMS_FAULT_CELL_VOLTAGE flag,
 *         millivolts. Testing_FK1: the 2025 BMS limits (2.70 V / 4.30 V,
 *         AMS_BmsConfig.h), the same ones that drive BMS_OK (PG10). AMS_GitHub
 *         uses the new cell's datasheet (2.50 V / 4.25 V): 4.30 V is above that
 *         cell's absolute maximum — pending decision (README).
 *         The LTC6813 hardware comparator thresholds in AMS_bms_driver.c
 *         (2.8 V / 4.2 V) are the 2025 values, unchanged. */
#define BMS_CELL_UNDERVOLTAGE_mV  BMS_SAFETY_CELL_UV_mV   /* Testing_FK1: 2025 BMS limit */
#define BMS_CELL_OVERVOLTAGE_mV   BMS_SAFETY_CELL_OV_mV   /* Testing_FK1: 2025 BMS limit */

/** @brief Consecutive out-of-range samples required before a fault latches.
 *         Same debounce depth as the ported original (4 samples). */
#define BMS_FAULT_DEBOUNCE_SAMPLES  4u

/**
 * @brief Debounce state for the cell-voltage safety check. One instance
 *        lives for the whole task lifetime and is passed in every cycle.
 */
typedef struct {
    uint8_t ui8_out_of_range_count;
} AMS_CellVoltageFaultState_t;

/**
 * @brief Faults when a cell is AT OR BELOW uv_threshold, or AT OR ABOVE
 *        ov_threshold (both bounds inclusive of the fault, not the safe
 *        range) — debounced over BMS_FAULT_DEBOUNCE_SAMPLES consecutive
 *        calls before reporting a fault. A single glitchy sample does not
 *        report a fault, matching the ported original's behaviour. Nothing
 *        latches: p_state->ui8_out_of_range_count resets to 0 as soon as a
 *        call sees every cell back in range, so a confirmed fault clears
 *        itself the moment readings recover — see b_BmsSafety_CheckCellVoltage()'s
 *        body, not a separate clear/reset function.
 *
 * @param  p_state          Debounce state to read and update in place.
 * @param  p_cell_mV         Array of per-cell voltages, millivolts.
 * @param  ui16_cell_count   Number of entries in p_cell_mV. Must be >= 1.
 * @param  ui16_uv_threshold_mV  Under-voltage threshold, millivolts.
 * @param  ui16_ov_threshold_mV  Over-voltage threshold, millivolts.
 * @retval true   fault confirmed (>= BMS_FAULT_DEBOUNCE_SAMPLES consecutive
 *                out-of-range readings).
 * @retval false  no fault (either all cells in range, or not enough
 *                consecutive bad samples yet).
 */
bool b_BmsSafety_CheckCellVoltage(AMS_CellVoltageFaultState_t *p_state,
                                   const uint16_t *p_cell_mV,
                                   uint16_t        ui16_cell_count,
                                   uint16_t        ui16_uv_threshold_mV,
                                   uint16_t        ui16_ov_threshold_mV);

/** @brief Error sentinel f_BmsSafety_NtcVoltageToTempC() returns for an
 *         out-of-range reading (disconnected or shorted NTC divider).
 *         Absolute zero — physically impossible as a real reading, so it's
 *         unambiguous as a sentinel. Exported (not just documented in
 *         prose) so callers can compare against it by name instead of a
 *         magic float literal — see Algorithms/AMS_bms_calc.c, which
 *         converts this to BMS_NTC_ERROR_SENTINEL_cC (AMS_DataStructs.h)
 *         for storage in the NTC fields of AMS_BMS_Data_t, and
 *         Algorithms/AMS_thermal_algorithms.c, which skips any entry equal
 *         to that constant rather than folding it into min/max/avg/delta. */
#define BMS_NTC_ERROR_SENTINEL_C   (-273.15f)

/**
 * @brief Converts one NTC voltage-divider reading to a temperature, via
 *        linear interpolation over a fixed resistance/temperature table
 *        (same table and pull-up/reference values as the ported original).
 *
 * @param  f_voltage_reading  Measured NTC node voltage, volts.
 * @retval Temperature in degrees Celsius, or BMS_NTC_ERROR_SENTINEL_C if
 *         the reading is out of the valid voltage range for the divider.
 */
float f_BmsSafety_NtcVoltageToTempC(float f_voltage_reading);

#endif /* ALGORITHMS_BMS_SAFETY_ALGORITHMS_H_ */
