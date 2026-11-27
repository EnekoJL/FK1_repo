/**
 * @file    AMS_bms_safety_output.h
 * @brief   Decides the level of the BMS safety outputs BMS_OK (PG10) and
 *          CHARGE_OK (PG11): true = HIGH = OK, false = LOW = open the BMS
 *          relay (Testing_FK1, new module).
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency. The
 *          caller (AMS_BMS_Task) feeds one sample per BMS cycle and writes
 *          the result to the pins through AMS_io_driver.
 *
 *          Ported from ProgramaAlcaniz_2025 safety_BMS() (same limits and
 *          times, AMS_BmsConfig.h), made fail-safe (MotoStudent D.4.7.5 /
 *          D.4.7.7 / D.4.7.8):
 *            - LOW from power-on until the first sample that is read OK and
 *              has no voltage and no temperature fault (2025: HIGH at boot,
 *              before any measurement).
 *            - Voltage fault for BMS_SAFETY_VOLTAGE_TRIP_MS in a row -> LOW.
 *              A failed read (PEC / no answer) counts as a voltage-fault
 *              sample (2025: not detected; a dead link only tripped through
 *              0xFFFF codes = 6.5 V).
 *            - Temperature fault for BMS_SAFETY_TEMP_TRIP_MS in a row -> LOW.
 *              An NTC in error (open / short, BMS_NTC_ERROR_SENTINEL_cC)
 *              counts as a temperature fault (D.3.5.4: the hottest point must
 *              be monitored; 2025 ignored it).
 *            - Not latched, as in 2025: the first good sample after a trip
 *              puts the output back HIGH.
 *          Times are in ms (2025 counted 1 s loop cycles; this task runs at
 *          250 ms), wrap-around safe.
 */
#ifndef ALGORITHMS_AMS_BMS_SAFETY_OUTPUT_H_
#define ALGORITHMS_AMS_BMS_SAFETY_OUTPUT_H_

#include <stdint.h>
#include <stdbool.h>

/** @brief One BMS cycle, already reduced to three facts. */
typedef struct {
    bool b_read_ok;         /**< LTC6813 read with no PEC error */
    bool b_voltage_fault;   /**< a cell out of [UV, OV] (ignored if !b_read_ok) */
    bool b_temp_fault;      /**< an NTC over OT or in error (ignored if !b_read_ok) */
} AMS_BmsSafetySample_t;

/** @brief State of the decision. One instance, owned by AMS_BMS_Task. */
typedef struct {
    bool     b_good_seen;               /**< a fully good sample since boot */
    bool     b_voltage_bad;             /**< voltage-fault run in progress */
    uint32_t ui32_voltage_bad_since_ms; /**< start of that run */
    bool     b_temp_bad;                /**< temperature-fault run in progress */
    uint32_t ui32_temp_bad_since_ms;    /**< start of that run */
    bool     b_output_ok;               /**< last decision (true = HIGH) */
} AMS_BmsSafetyOutput_t;

/** @brief Power-on state: output LOW (not OK). NULL ignored. */
void vd_BmsSafetyOut_Init(AMS_BmsSafetyOutput_t *p_state);

/**
 * @brief  Feeds one sample and returns the output level.
 * @param  p_state       Decision state, updated in place.
 * @param  p_sample      This cycle's facts.
 * @param  ui32_now_ms   Current time in ms (wrap-around safe).
 * @param  ui32_voltage_trip_ms  e.g. BMS_SAFETY_VOLTAGE_TRIP_MS.
 * @param  ui32_temp_trip_ms     e.g. BMS_SAFETY_TEMP_TRIP_MS.
 * @retval true  HIGH = OK.
 * @retval false LOW = open the relay (also for NULL arguments).
 */
bool b_BmsSafetyOut_Update(AMS_BmsSafetyOutput_t *p_state, const AMS_BmsSafetySample_t *p_sample,
                           uint32_t ui32_now_ms, uint32_t ui32_voltage_trip_ms, uint32_t ui32_temp_trip_ms);

/**
 * @brief  true if any cell is below @p ui16_uv_mV or above @p ui16_ov_mV
 *         (2025 rule: strict comparisons). NULL or count 0 = true (fault).
 */
bool b_BmsSafetyOut_IsVoltageFault(const uint16_t *p_cell_mV, uint16_t ui16_cell_count,
                                   uint16_t ui16_uv_mV, uint16_t ui16_ov_mV);

/**
 * @brief  true if any NTC is above @p i16_ot_cC or equals @p i16_error_cC
 *         (open / short sentinel). NULL or count 0 = true (fault).
 */
bool b_BmsSafetyOut_IsTempFault(const int16_t *p_ntc_cC, uint8_t ui8_ntc_count,
                                int16_t i16_ot_cC, int16_t i16_error_cC);

#endif /* ALGORITHMS_AMS_BMS_SAFETY_OUTPUT_H_ */
