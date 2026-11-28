/**
 * @file    AMS_BMS_Task.c
 * @brief   RTOS task for the LTC6813 battery pack BMS. Single writer of
 *          AMS_BMS_Data_t.
 *
 * Every 100 ms (BMS_TASK_PERIOD_MS; Test_4_09_2025's bms_loop() ran every
 * ~250 ms; 10 Hz since 2026-11-28, a read takes ~8 ms), a list of
 * prv_ steps:
 *   1. b_BMS_Driver_ReadRawCodes() -> raw LTC6813 codes (Drivers_Custom, SPI only).
 *      A failed read (PEC error) skips the cycle and counts in ui16_pec_errors.
 *   2. vd_BmsCalc_FromRawCodes()   -> per-cell mV, pack voltage, NTCs by role
 *                                      (Algorithms, pure, AMS_BmsConfig.h map)
 *   3. vd_CellStats_Compute()      -> cell-voltage dispersion (Algorithms, pure)
 *   4. b_BmsSafety_CheckCellVoltage() -> debounced UV/OV fault flag
 *                                         (Testing_FK1: 2025 BMS limits)
 *   5. prv_update_safety_output()  -> BMS_OK (PG10) / CHARGE_OK (PG11), every
 *      cycle, also when the read failed (Algorithms/AMS_bms_safety_output.h)
 *   6. b_Broker_Update_BMSData()   -> publish the snapshot
 *   7. b_Logger_WriteEvent(LOG_SRC_BMS_SPI) -> SD log record v2 (LogPayload_FromBms)
 *
 * Balancing: AMS_BMS_Data_t.balance is prepared but stays OFF / mask 0
 * (no balancing logic yet).
 *
 * Console: one line when a fault or PEC-error streak starts and one when it
 * ends (never every cycle).
 *
 * Testing_FK1 (adapted copy of AMS_GitHub): this task owns the BMS safety
 * outputs, ported from ProgramaAlcaniz_2025 safety_BMS() and made fail-safe.
 */
#include "Middleware/AMS_BMS_Task.h"
#include "Middleware/AMS_DataBroker.h"
#include "Drivers_Custom/AMS_bms_driver.h"
#include "Algorithms/AMS_bms_safety_algorithms.h"
#include "Algorithms/AMS_bms_safety_output.h"
#include "Drivers_Custom/AMS_io_driver.h"
#include "Algorithms/AMS_bms_calc.h"
#include "Algorithms/AMS_cell_stats.h"
#include "Algorithms/AMS_log_payloads.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Algorithms/AMS_log_decimator.h"
#include "AMS_LogConfig.h"             /* LOG_DIVIDER_BMS, BMS_TASK_PERIOD_MS */

static LogDecimator_t s_log_bms;       /**< 0x40, LOG_RATE_BMS_HZ */
#include "cmsis_os.h"
#include <stdio.h>
#include "AMS_log.h"                   /* AMS_LOG (Debug only) / AMS_LOG_ERROR (always) */


void vd_BMS_Task_Init(SPI_HandleTypeDef *phspi)
{
    vd_LogDecim_Init(&s_log_bms, (uint16_t)LOG_DIVIDER_BMS);
    if (!b_BMS_Driver_Init(phspi)) {
        AMS_LOG_ERROR("[BMS] WARNING: init readback PEC error — check SPI2 wiring (PB14/PB15/PD3) and CS (PH6)\r\n");
    }
}

/** Failed LTC6813 reads since boot, saturating; published in every snapshot. */
static uint16_t s_ui16_pec_errors = 0u;

/* Console messages only on state changes (entering / leaving a failure),
 * never every 100 ms cycle: project rule, console <= 1 Hz in real-time loops. */
static bool s_b_reads_failing  = false;
static bool s_b_voltage_faulty = false;

/** BMS_OK decision state and its last result (read by the dashboard). */
static AMS_BmsSafetyOutput_t s_safety_out;
static volatile bool         s_b_safety_ok = false;

static void prv_count_pec_error(void)
{
    if (s_ui16_pec_errors < UINT16_MAX) {
        s_ui16_pec_errors++;
    }
    if (!s_b_reads_failing) {
        s_b_reads_failing = true;
        AMS_LOG_ERROR("[BMS] WARNING: measurement PEC error, snapshots skipped until reads recover\r\n");
    }
}

static void prv_note_read_ok(void)
{
    if (s_b_reads_failing) {
        s_b_reads_failing = false;
        AMS_LOG("[BMS] reads OK again (%u PEC errors since boot)\r\n", (unsigned)s_ui16_pec_errors);
    }
}

/** Raw codes -> cell mV, pack voltage, NTCs by role, min/max/mean cell, PEC count. */
static void prv_build_snapshot(const AMS_BmsRawCodes_t *p_raw, AMS_BMS_Data_t *p_snapshot)
{
    vd_BmsCalc_FromRawCodes(p_raw, p_snapshot);
    vd_CellStats_Compute(p_snapshot->ui16_cell_mV, BMS_TOTAL_CELLS, &p_snapshot->cell_stats);
    p_snapshot->ui16_pec_errors = s_ui16_pec_errors;
    /* balance stays zero (OFF): prepared only. i32_pack_current_mA and
     * ui16_soc_percent_x10 stay 0 — no producer yet (IVT-S). */
}

/** Debounced UV/OV check; sets BMS_FAULT_CELL_VOLTAGE. */
static void prv_check_cell_voltage(AMS_CellVoltageFaultState_t *p_fault_state, AMS_BMS_Data_t *p_snapshot)
{
    const bool b_fault = b_BmsSafety_CheckCellVoltage(p_fault_state,
                                                      p_snapshot->ui16_cell_mV,
                                                      BMS_TOTAL_CELLS,
                                                      BMS_CELL_UNDERVOLTAGE_mV,
                                                      BMS_CELL_OVERVOLTAGE_mV);
    if (b_fault) {
        p_snapshot->ui32_fault_flags |= BMS_FAULT_CELL_VOLTAGE;
    }
    if (b_fault && !s_b_voltage_faulty) {
        AMS_LOG_ERROR("[BMS] FAULT: cell voltage out of range (cell %u = %umV or cell %u = %umV)\r\n",
               p_snapshot->cell_stats.ui8_min_cell_id, p_snapshot->cell_stats.ui16_min_mV,
               p_snapshot->cell_stats.ui8_max_cell_id, p_snapshot->cell_stats.ui16_max_mV);
    } else if (!b_fault && s_b_voltage_faulty) {
        AMS_LOG("[BMS] cell voltage back in range\r\n");
    }
    s_b_voltage_faulty = b_fault;
}

/** One safety-output step: decide and drive BMS_OK (PG10) + CHARGE_OK (PG11).
 *  @p p_snapshot is NULL when the LTC6813 read failed this cycle. */
static void prv_update_safety_output(AMS_BMS_Data_t *p_snapshot)
{
    AMS_BmsSafetySample_t sample = { .b_read_ok = (p_snapshot != NULL) };
    if (p_snapshot != NULL) {
        sample.b_voltage_fault = b_BmsSafetyOut_IsVoltageFault(p_snapshot->ui16_cell_mV, BMS_TOTAL_CELLS,
                                                               BMS_SAFETY_CELL_UV_mV, BMS_SAFETY_CELL_OV_mV);
        sample.b_temp_fault    = b_BmsSafetyOut_IsTempFault(p_snapshot->i16_pack_ntc_cC, BMS_NTC_PACK_COUNT,
                                                            BMS_SAFETY_CELL_OT_cC, BMS_NTC_ERROR_SENTINEL_cC);
    }
    const bool b_ok = b_BmsSafetyOut_Update(&s_safety_out, &sample, osKernelGetTickCount(),
                                            BMS_SAFETY_VOLTAGE_TRIP_MS, BMS_SAFETY_TEMP_TRIP_MS);
    vd_IO_SetActive(IO_OUT_BMS_OK, b_ok);
    vd_IO_SetActive(IO_OUT_CHARGE_OK, b_ok);

    if (b_ok != s_b_safety_ok) {
        if (b_ok) {
            AMS_LOG("[BMS] BMS_OK HIGH (safety loop closed)\r\n");
        } else {
            AMS_LOG_ERROR("[BMS] BMS_OK LOW (safety loop open)\r\n");
        }
    }
    s_b_safety_ok = b_ok;

    if (p_snapshot != NULL) {
        if (sample.b_temp_fault) {
            p_snapshot->ui32_fault_flags |= BMS_FAULT_CELL_TEMP;
        }
        if (!b_ok) {
            p_snapshot->ui32_fault_flags |= BMS_FAULT_SAFETY_OPEN;
        }
    }
}

bool b_BMS_IsSafetyOutputOk(void)
{
    return s_b_safety_ok;
}

static void prv_publish(const AMS_BMS_Data_t *p_snapshot)
{
    if (!b_Broker_Update_BMSData(p_snapshot)) {
        AMS_LOG_ERROR("[BMS] WARNING: Broker write failed, snapshot dropped\r\n");
    }
}

/** SD black box: raw cells + NTCs + decisions for post-analysis. After the
 *  Broker write, never while holding its mutex. false = not recording or SD
 *  stall: not this task's problem. */
static void prv_log_snapshot(const AMS_BMS_Data_t *p_snapshot)
{
    if (!b_LogDecim_Tick(&s_log_bms)) {
        return;   /* LOG_RATE_BMS_HZ below the 10 Hz task rate */
    }
    const LogPayloadBms_t log_bms = LogPayload_FromBms(p_snapshot);
    (void)b_Logger_WriteEvent(LOG_SRC_BMS_SPI, &log_bms, (uint8_t)sizeof(log_bms));
}

void vd_BMS_Manager_TaskProcess(void)
{
    AMS_CellVoltageFaultState_t fault_state = {0};

    vd_BmsSafetyOut_Init(&s_safety_out);   /* BMS_OK LOW until a good sample */

    /* Fixed rate: the next read starts BMS_TASK_PERIOD_MS after the previous
     * one started (osDelay would add the ~8 ms read time to every period). */
    uint32_t ui32_next_ms = osKernelGetTickCount();
    for (;;) {
        AMS_BMS_Data_t    snapshot = {0};
        AMS_BmsRawCodes_t raw;

        if (b_BMS_Driver_ReadRawCodes(&raw)) {
            prv_note_read_ok();
            prv_build_snapshot(&raw, &snapshot);
            prv_check_cell_voltage(&fault_state, &snapshot);
            prv_update_safety_output(&snapshot);
            prv_publish(&snapshot);
            prv_log_snapshot(&snapshot);
        } else {
            prv_count_pec_error();
            prv_update_safety_output(NULL);   /* a failed read counts as a voltage fault */
        }
        ui32_next_ms += BMS_TASK_PERIOD_MS;
        if ((int32_t)(osKernelGetTickCount() - ui32_next_ms) >= 0) {
            ui32_next_ms = osKernelGetTickCount() + 1u;   /* overran a whole period: resync, no burst */
        }
        (void)osDelayUntil(ui32_next_ms);
    }
}
