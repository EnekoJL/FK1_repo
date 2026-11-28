/**
 * @file    AMS_DataTypes.h
 * @brief   Constants, macros and definitions for the AMS project.
 *          For data structures (structs/enums), use AMS_DataStructs.h.
 */

#ifndef AMS_DATATYPES_H_
#define AMS_DATATYPES_H_

#include <stdint.h>
#include "AMS_DataStructs.h" /* Included for backwards compatibility */

/* =========== SYSTEM CONFIGURATION =========== */

#define ADC_SAMPLE_COUNT        10u  /**< Conversions averaged per channel before one update */

/* --- Producer update rates (how often each source has new data) ---
 * The trigger rates must match Testing_FK1.ioc (test/check_ioc_config.py
 * checks TIM2 and TIM8). The SD log rates derived from these live in
 * AMS_LogConfig.h.
 */
#define ADC1_TRIGGER_HZ         40u    /**< TIM2 TRGO: 90 MHz / 90 / 25000       */
#define ADC2_TRIGGER_HZ         1000u  /**< TIM8 TRGO: 180 MHz / 180 / 1000      */
#define ADC1_UPDATE_HZ          (ADC1_TRIGGER_HZ / ADC_SAMPLE_COUNT)  /**< 4 Hz: 12 V, MCU, VDDA, coolant */
#define ADC2_UPDATE_HZ          (ADC2_TRIGGER_HZ / ADC_SAMPLE_COUNT)  /**< 100 Hz: suspension, pump pot  */
#define BMS_TASK_PERIOD_MS      100u   /**< AMS_BMS_Task cycle: one LTC6813 read (28 cells + aux, ~8 ms) = 10 Hz */
#define ALGORITHMS_TASK_PERIOD_MS 10u  /**< AMS_Algorithms_Task cycle (button sampling) */

/* --- ADC1 DMA scan layout (TIM2 TRGO, 40 Hz) ---
 * ADC1 scan order (set by CubeMX, must match Testing_FK1.ioc):
 *   Rank 1: CH9          (PB1, ADC_12V: 12V battery sense)
 *   Rank 2: CH18         (internal Temperature Sensor)
 *   Rank 3: CH17         (internal VREFINT)
 * DMA buffer is interleaved: [CH9, TEMP, VREF, CH9, ...]
 * Testing_FK1: ADC1 only (no coolant NTCs, no ADC2 / suspension / pump pot).
 */
#define ADC1_NUM_CHANNELS       3u   /**< Number of ranks in ADC1 scan sequence */
#define ADC1_IDX_BATTERY        0u   /**< Buffer offset for CH9  (battery)      */
#define ADC1_IDX_TEMP_SENSOR    1u   /**< Buffer offset for CH18 (temperature)  */
#define ADC1_IDX_VREFINT        2u   /**< Buffer offset for CH17 (VREFINT)      */

/* --- ADC2 DMA scan layout (TIM8 TRGO, 1 kHz) ---
 *   Rank 1: CH12         (PC2, ADC_SUSP1: front suspension pot)
 *   Rank 2: CH13         (PC3, ADC_SUSP2: rear suspension pot)
 *   Rank 3: CH4          (PA4, ADC_POT1: coolant pump speed pot)
 */
#define ADC2_NUM_CHANNELS       3u   /**< Number of ranks in ADC2 scan sequence */
#define ADC2_IDX_SUSP_FRONT     0u   /**< Buffer offset for CH12 (suspension 1) */
#define ADC2_IDX_SUSP_REAR      1u   /**< Buffer offset for CH13 (suspension 2) */
#define ADC2_IDX_PUMP_POT       2u   /**< Buffer offset for CH4  (pump pot)     */

/* --- VREFINT Factory Calibration (STM32F469, VDDA = 3.3 V @ factory) ---
 * ROM address: 0x1FFF7A2A-0x1FFF7A2B (16-bit, little-endian)
 * Stores the 12-bit ADC count of VREFINT measured at VDDA = 3.3 V.
 * Used to back-calculate the actual board supply voltage.
 */
#define AMS_VREFINT_CAL_ADDR    ((volatile uint16_t *)0x1FFF7A2AU)
#define VREFINT_CAL_MV          3300u  /**< VDDA at which factory cal was done (mV) */
#define ADC_MAX_COUNT           4095u  /**< 12-bit ADC full-scale count             */

/* --- Temperature Sensor Factory Calibration (STM32F469) ---
 * TS_CAL1: 12-bit count at 30 °C,  VDDA = 3.3 V  (ROM: 0x1FFF7A2C)
 * TS_CAL2: 12-bit count at 110 °C, VDDA = 3.3 V  (ROM: 0x1FFF7A2E)
 * Formula (RM0386 §13.10):
 *   T_cC = ((TS_scaled - TS_CAL1) * (110-30)*100) / (TS_CAL2 - TS_CAL1) + 30*100
 * where TS_scaled = TS_raw * VREFINT_CAL_MV / VDDA_actual_mV
 * Result is in centi-degrees Celsius (e.g. 2547 = 25.47 °C).
 */
#define TS_CAL1_ADDR            ((volatile uint16_t *)0x1FFF7A2CU)
#define TS_CAL2_ADDR            ((volatile uint16_t *)0x1FFF7A2EU)
#define TS_CAL1_TEMP_C          30     /**< Temperature (°C) when TS_CAL1 was sampled */
#define TS_CAL2_TEMP_C          110    /**< Temperature (°C) when TS_CAL2 was sampled */

/* --- SD logger: f_sync period ---
 * Interval for AMS_Logger_Task to force a physical commit (f_sync: FAT +
 * directory entry with file size).
 */
#define LOGGER_SD_SYNC_PERIOD_MS  1000u

/* --- Physical sensor ranges --- */
#define POT_SUPPLY_VOLTAGE_MV       5000u  /**< 5V pot supply in millivolts */
#define VOLTAJE_ALIMENTACION_POT_MV POT_SUPPLY_VOLTAGE_MV /* Backwards compatibility alias */

/* Suspension sensors: AiM ECLIPSE linear potentiometers
 * (docs/datasheets/suspension/). Output 500 mV = 0 travel, 4500 mV = full
 * travel (5 V supply). On the board: sensor -> 3k6 -> ADC pin -> 10k -> GND,
 * so V_pin = V_sensor * 10 / 13.6 and V_sensor = V_pin * 136 / 100. */
#define POT_SIGNAL_ZERO_MV          500u   /**< Sensor output at 0 travel */
#define POT_SIGNAL_FULL_MV          4500u  /**< Sensor output at full travel */
#define POT_DIVIDER_NUM             136u   /**< (3k6 + 10k) / 10k = 136 / 100 */
#define POT_DIVIDER_DEN             100u
#define POT_SUSP_1_RANGE_MM         150u   /**< Front suspension potentiometer range in mm */
#define RANGO_POT_SUSP_1_MM         POT_SUSP_1_RANGE_MM   /* Backwards compatibility alias */

#define POT_SUSP_2_RANGE_MM         50u    /**< Rear suspension potentiometer range in mm */
#define RANGO_POT_SUSP_2_MM         POT_SUSP_2_RANGE_MM   /* Backwards compatibility alias */

/* --- LED blink durations (ms) --- */
#define LED_BLINK_DURATION_GREEN_ms   200u
#define LED_BLINK_DURATION_RED_ms     200u
#define LED_BLINK_DURATION_BLUE_ms    200u
#define LED_BLINK_DURATION_ORANGE_ms  200u

/* --- Flash magic word --- */
#define AMS_FLASH_RECORD_MAGIC  0xAEC01AD0u

#endif /* AMS_DATATYPES_H_ */
