/**
 * @file    AMS_bms_safety_output.c
 * @brief   See AMS_bms_safety_output.h. Pure, host-tested
 *          (test/test_AMS_bms_safety_output.c).
 */
#include "Algorithms/AMS_bms_safety_output.h"
#include <stddef.h>

void vd_BmsSafetyOut_Init(AMS_BmsSafetyOutput_t *p_state)
{
    if (p_state == NULL) {
        return;
    }
    *p_state = (AMS_BmsSafetyOutput_t){0};   /* b_output_ok = false: LOW at boot */
}

/** Tracks one fault run. true = the run has lasted at least ui32_trip_ms. */
static bool prv_run_tripped(bool b_fault_now, bool *p_b_running, uint32_t *p_ui32_since_ms,
                            uint32_t ui32_now_ms, uint32_t ui32_trip_ms)
{
    if (!b_fault_now) {
        *p_b_running = false;
        return false;
    }
    if (!*p_b_running) {
        *p_b_running = true;
        *p_ui32_since_ms = ui32_now_ms;
    }
    return (uint32_t)(ui32_now_ms - *p_ui32_since_ms) >= ui32_trip_ms;
}

bool b_BmsSafetyOut_Update(AMS_BmsSafetyOutput_t *p_state, const AMS_BmsSafetySample_t *p_sample,
                           uint32_t ui32_now_ms, uint32_t ui32_voltage_trip_ms, uint32_t ui32_temp_trip_ms)
{
    if ((p_state == NULL) || (p_sample == NULL)) {
        return false;
    }

    /* A failed read says nothing about temperatures: it keeps the current
     * temperature run as it is and counts as a voltage-fault sample. */
    const bool b_voltage_fault = !p_sample->b_read_ok || p_sample->b_voltage_fault;
    const bool b_temp_fault    = p_sample->b_read_ok ? p_sample->b_temp_fault : p_state->b_temp_bad;

    const bool b_voltage_trip = prv_run_tripped(b_voltage_fault, &p_state->b_voltage_bad,
                                                &p_state->ui32_voltage_bad_since_ms,
                                                ui32_now_ms, ui32_voltage_trip_ms);
    const bool b_temp_trip    = prv_run_tripped(b_temp_fault, &p_state->b_temp_bad,
                                                &p_state->ui32_temp_bad_since_ms,
                                                ui32_now_ms, ui32_temp_trip_ms);

    if (!b_voltage_fault && !b_temp_fault) {
        p_state->b_good_seen = true;
    }
    p_state->b_output_ok = p_state->b_good_seen && !b_voltage_trip && !b_temp_trip;
    return p_state->b_output_ok;
}

bool b_BmsSafetyOut_IsVoltageFault(const uint16_t *p_cell_mV, uint16_t ui16_cell_count,
                                   uint16_t ui16_uv_mV, uint16_t ui16_ov_mV)
{
    if ((p_cell_mV == NULL) || (ui16_cell_count == 0u)) {
        return true;
    }
    for (uint16_t i = 0u; i < ui16_cell_count; i++) {
        if ((p_cell_mV[i] < ui16_uv_mV) || (p_cell_mV[i] > ui16_ov_mV)) {
            return true;
        }
    }
    return false;
}

bool b_BmsSafetyOut_IsTempFault(const int16_t *p_ntc_cC, uint8_t ui8_ntc_count,
                                int16_t i16_ot_cC, int16_t i16_error_cC)
{
    if ((p_ntc_cC == NULL) || (ui8_ntc_count == 0u)) {
        return true;
    }
    for (uint8_t i = 0u; i < ui8_ntc_count; i++) {
        if ((p_ntc_cC[i] == i16_error_cC) || (p_ntc_cC[i] > i16_ot_cC)) {
            return true;
        }
    }
    return false;
}
