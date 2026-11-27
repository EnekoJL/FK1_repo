/**
 * @file    AMS_Algorithms_Task.c
 * @brief   Single task hosting every derived/calculated value: current,
 *          charge/SOC, telemetry, Aux button. Each section below reads its own
 *          Broker domain, calls its own single-responsibility Algorithms
 *          module, and writes its own output — they do not share state or
 *          call into each other. Deleting or reordering one section has no
 *          effect on the others.
 *
 *          Why one task instead of four small ones: none of these four
 *          things is expensive enough to justify its own stack/TCB, and
 *          keeping "where does derived data get (re)computed" in one place
 *          is easier for a rotating team to find than four scattered tasks.
 *          The actual math for each section still lives in its own
 *          Algorithms source file — this file is orchestration only (read
 *          Broker -> call algorithm -> write Broker), same as every other
 *          task in this codebase.
 *
 *          KNOWN TRADEOFF — read before touching the CURRENT/SOC sections:
 *          this task polls the Broker's latest AMS_BMS_Data_t.i32_pack_
 *          current_mA once per loop (currently 10ms). Coulomb counting
 *          (the SOC section) is only as accurate as this loop's period is
 *          fast relative to how quickly pack current actually changes —
 *          the Broker only holds the LATEST sample, so if a future BMS
 *          task ever samples current faster than this loop polls, current
 *          transients between polls are invisible to the Ah integral. If
 *          that turns out to matter once real BMS hardware exists, move
 *          just the CURRENT/SOC folds into the BMS task's own acquisition
 *          loop instead (it sees every sample with an exact dt).
 *          Telemetry has the same "sees the Broker's
 *          latest, not every sample" property, but GPS fixes arrive far
 *          slower than this loop polls, so it's a non-issue there.
 *
 *          THERMAL (4th section, below) reads AMS_BMS_Data_t.i16_pack_ntc_cC[] (10 pack NTCs),
 *          written by AMS_BMS_Task every ~250ms — real as of that task
 *          existing, no longer a placeholder like CURRENT/SOC above.
 *
 *          Sections, in loop order: 1 Current, 2 Charge/SOC, 4 Thermal (one
 *          step: they fold the same BMS snapshot into the same stats struct),
 *          3 Telemetry, 5 Buttons (PA0 + PG14), 6 Record toggle. The loop is a
 *          list of prv_ steps.
 *
 *          Testing_FK1 (adapted copy of AMS_GitHub): no LED manager, no
 *          coolant pump. Two rider inputs that do the same thing: the blue
 *          user button (PA0) and the Aux button (PG14), each with its own
 *          press classifier:
 *            SHORT press  -> next dashboard page (AMS_UiEvents),
 *            LONG  press  -> SD recording on / off (AMS_record_control).
 *          The thermal fold sees the 5 pack NTCs of the 2025 BMS.
 */

#include "Middleware/AMS_Algorithms_Task.h"
#include "AMS_DataTypes.h"             /* ALGORITHMS_TASK_PERIOD_MS */
#include "Middleware/AMS_DataBroker.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Middleware/AMS_UiEvents.h"
#include "Drivers_Custom/AMS_io_driver.h"
#include "Algorithms/AMS_record_control.h"
#include "Algorithms/AMS_button_press.h"
#include "Algorithms/AMS_current_algorithms.h"
#include "Algorithms/AMS_charge_algorithms.h"
#include "Algorithms/AMS_telemetry_algorithms.h"
#include "Algorithms/AMS_thermal_algorithms.h"
#include "cmsis_os.h"
#include <stdio.h>
#include "AMS_log.h"                   /* AMS_LOG (Debug only) / AMS_LOG_ERROR (always) */
#include <stdlib.h> /* abs() */

/* State owned by each step below. Each step touches only its own struct. */
typedef struct {
    AMS_CurrentAccumulator_t current;
    AMS_ChargeAccumulator_t  charge;
    AMS_ThermalAccumulator_t thermal;
} prv_BatteryAccs_t;

typedef struct {
    AMS_RecordCtrl_t  ctrl;
    bool              b_record_wanted;   /* last value sent to the logger */
} prv_RecordState_t;

/* -----------------------------------------------------------------------
 * Sections 1, 2 and 4: CURRENT, CHARGE/SOC and THERMAL.
 *
 * One Broker read of AMS_BMS_Data_t and one Get/mutate/Update pair for
 * AMS_BatteryStats_Data_t, shared by the three folds — they read the same
 * BMS snapshot and write different members of the same stats struct, so one
 * lock pair per struct per pass is enough, and the three fold from the SAME
 * snapshot (not three separately-fetched ones a preempting write could have
 * changed between). Still exactly one writer of AMS_BatteryStats_Data_t.
 *
 *  1. CURRENT — peak discharge/charge current, session + lifetime.
 *     Input: AMS_BMS_Data_t.i32_pack_current_mA (still a placeholder until
 *     a pack-current producer exists, so this folds zeros until then).
 *  2. CHARGE / SOC — Ah discharged/charged (coulomb counting), session +
 *     lifetime. Same input as CURRENT, different question ("how much moved
 *     total" vs "worst instant") — see AMS_current_algorithms.h.
 *  4. THERMAL — max/min/avg/delta cell temperature, session-worst.
 *     Input: AMS_BMS_Data_t.i16_pack_ntc_cC[] (the BMS_NTC_PACK_COUNT
 *     pack NTCs; balancing-area / critical-point NTCs are not cells).
 * ----------------------------------------------------------------------- */
static void prv_update_battery_stats(prv_BatteryAccs_t *p_accs)
{
    AMS_BMS_Data_t bms = {0};
    AMS_BatteryStats_Data_t stats = {0};
    if (!b_Broker_Get_BMSData(&bms) || !b_Broker_Get_BatteryStats(&stats)) {
        return;
    }

    bool b_stats_dirty = false;

    AMS_CurrentStats_t current_stats = {0};
    if (b_CurrentCalc_Fold(&p_accs->current, bms.i32_pack_current_mA, &current_stats)) {
        stats.current = current_stats;
        b_stats_dirty = true;
    }

    AMS_ChargeStats_t charge_stats = {0};
    if (b_ChargeCalc_Fold(&p_accs->charge, bms.i32_pack_current_mA,
                           osKernelGetTickCount(), &charge_stats)) {
        stats.charge = charge_stats;
        b_stats_dirty = true;
    }

    AMS_ThermalStats_t thermal_stats = {0};
    if (b_ThermalCalc_Fold(&p_accs->thermal, bms.i16_pack_ntc_cC, BMS_NTC_PACK_COUNT, &thermal_stats)) {
        stats.thermal = thermal_stats;
        b_stats_dirty = true;
    }

    if (b_stats_dirty && !b_Broker_Update_BatteryStats(&stats)) {
        AMS_LOG_ERROR("[ALGO] WARNING: Broker write failed, battery stats dropped\r\n");
    }
}

/** Prints one telemetry line using integer parts only (no float printf). */
static void prv_print_telemetry(const AMS_Telemetry_Data_t *p_tel)
{
    unsigned long dist_m = (unsigned long)p_tel->ui32_total_distance_m;

    int32_t i32_max_v_i = p_tel->i32_max_vel_kmh_x1000 / 1000;
    int32_t i32_max_v_d = abs((int)(p_tel->i32_max_vel_kmh_x1000 % 1000)) / 100;

    int32_t i32_avg_v_i = p_tel->i32_avg_vel_kmh_x1000 / 1000;
    int32_t i32_avg_v_d = abs((int)(p_tel->i32_avg_vel_kmh_x1000 % 1000)) / 100;

    int32_t i32_max_a_i = p_tel->i32_max_accel_ms2_x1000 / 1000;
    int32_t i32_max_a_d = abs((int)(p_tel->i32_max_accel_ms2_x1000 % 1000)) / 10;

    int32_t i32_max_d_i = p_tel->i32_max_decel_ms2_x1000 / 1000;
    int32_t i32_max_d_d = abs((int)(p_tel->i32_max_decel_ms2_x1000 % 1000)) / 10;

    AMS_LOG("[TELEMETRY] Dist: %lu m | MaxV: %ld.%01ld km/h | AvgV: %ld.%01ld km/h | MaxAcc: %ld.%02ld m/s2 | MaxDec: %ld.%02ld m/s2\r\n",
           (unsigned long)dist_m, (long)i32_max_v_i, (long)i32_max_v_d,
           (long)i32_avg_v_i, (long)i32_avg_v_d,
           (long)i32_max_a_i, (long)i32_max_a_d,
           (long)i32_max_d_i, (long)i32_max_d_d);
}

/* -----------------------------------------------------------------------
 * Section 3: TELEMETRY — odometer, max/avg speed, max accel/decel
 * (session + lifetime), derived from GPS fixes. Publishes on every new
 * fix and rate-limits console print to 1 Hz.
 * ----------------------------------------------------------------------- */
static void prv_update_telemetry(AMS_TelemetryAccumulator_t *p_acc)
{
    static uint32_t s_ui32_last_print_tick_ms = 0U;

    GPS_Data_t gps = {0};
    if (!b_Broker_Get_GPSData(&gps)) {
        return;
    }

    AMS_Telemetry_Data_t telemetry = {0};
    if (!b_TelemetryCalc_ProcessFix(p_acc, &gps, &telemetry)) {
        return;
    }

    if (!b_Broker_Update_TelemetryData(&telemetry)) {
        AMS_LOG_ERROR("[ALGO] WARNING: Broker write failed, telemetry dropped\r\n");
    }

    const uint32_t ui32_now_ms = osKernelGetTickCount();
    if ((ui32_now_ms - s_ui32_last_print_tick_ms) >= 1000U) {
        s_ui32_last_print_tick_ms = ui32_now_ms;
        prv_print_telemetry(&telemetry);
    }
}

/* -----------------------------------------------------------------------
 * Section 5: BUTTONS (PA0 blue + PG14 Aux) — sample/debounce the inputs
 * (AMS_io_driver, this task is its single caller) and classify each button's
 * press on its own: SHORT on either = next dashboard page (posted here),
 * LONG on either = returned for the record toggle.
 * ----------------------------------------------------------------------- */
typedef struct {
    AMS_ButtonPress_t user;   /**< PA0 blue user button */
    AMS_ButtonPress_t aux;    /**< PG14 Aux button */
} prv_Buttons_t;

static bool prv_update_buttons(prv_Buttons_t *p_btns)
{
    const uint32_t ui32_now_ms = osKernelGetTickCount();
    vd_IO_Process(ui32_now_ms);

    const AMS_ButtonEvent_t e_user = e_ButtonPress_Update(&p_btns->user, b_IO_IsActive(IO_IN_BTN_USER),
                                                          ui32_now_ms, BUTTON_LONG_PRESS_MS);
    const AMS_ButtonEvent_t e_aux  = e_ButtonPress_Update(&p_btns->aux, b_IO_IsActive(IO_IN_BTN_AUX),
                                                          ui32_now_ms, BUTTON_LONG_PRESS_MS);
    if ((e_user == BUTTON_EVENT_SHORT) || (e_aux == BUTTON_EVENT_SHORT)) {
        vd_UiEvents_PostNextPage();
    }
    return (e_user == BUTTON_EVENT_LONG) || (e_aux == BUTTON_EVENT_LONG);
}

/* -----------------------------------------------------------------------
 * Section 6: RECORD TOGGLE — PA0 or PG14 held 1 s toggles SD recording. The logger
 * is told only on change (SetRecording wakes the logger thread). The armed
 * state goes to the dashboard (REC chip), next to b_Logger_IsRecording().
 * ----------------------------------------------------------------------- */
static void prv_update_record_button(prv_RecordState_t *p_rec, bool b_toggle_request)
{
    const bool b_record_now = b_RecordCtrl_Update(&p_rec->ctrl, b_toggle_request);
    if (b_record_now != p_rec->b_record_wanted) {
        p_rec->b_record_wanted = b_record_now;
        vd_Logger_SetRecording(b_record_now);
    }
    vd_UiEvents_SetRecordArmed(b_RecordCtrl_IsArmed(&p_rec->ctrl));
}

void vd_Algorithms_Task_Init(void)
{
}

void vd_Algorithms_Manager_TaskProcess(void)
{
    /* TODO: seed lifetime baselines (charge/current) once flash persistence
     * exists (parked, see AMS_Flash_Record_t in AMS_DataStructs.h). */
    prv_BatteryAccs_t          battery_accs  = {0};
    AMS_TelemetryAccumulator_t telemetry_acc = {0};
    prv_RecordState_t          record        = {0};
    prv_Buttons_t              buttons;

    vd_RecordCtrl_Init(&record.ctrl);
    /* A button already held at power-on is not a press. */
    vd_ButtonPress_Init(&buttons.user, b_IO_IsActive(IO_IN_BTN_USER));
    vd_ButtonPress_Init(&buttons.aux,  b_IO_IsActive(IO_IN_BTN_AUX));

    for (;;) {
        prv_update_battery_stats(&battery_accs);                  /* 1, 2, 4: current, charge, thermal */
        prv_update_telemetry(&telemetry_acc);                     /* 3 */
        const bool b_long = prv_update_buttons(&buttons);         /* 5: short = next page */
        prv_update_record_button(&record, b_long);                /* 6: long = REC on/off */
        osDelay(ALGORITHMS_TASK_PERIOD_MS);
    }
}
