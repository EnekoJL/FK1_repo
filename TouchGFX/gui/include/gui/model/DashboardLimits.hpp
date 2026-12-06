/**
 * @file    DashboardLimits.hpp
 * @brief   Every threshold and scale the dashboard uses, in one place.
 *          Each value says where it comes from. "ASSUMPTION" = not in any
 *          document yet: to be confirmed by the team.
 */
#ifndef DASHBOARDLIMITS_HPP
#define DASHBOARDLIMITS_HPP

/* --- Motor speed: MS2627 Official Electric Motor guide §3.1 (CIRCE-MS2425) --- */
#define DASH_RPM_NOMINAL_rpm        4500   /* nominal speed: amber zone starts here      */
#define DASH_RPM_MAX_rpm            6000   /* peak speed: red zone / shift light         */
#define DASH_RPM_SCALE_MAX_rpm      7000   /* end of the gauge scale                     */
#define DASH_RPM_MAJOR_TICK_rpm     1000
#define DASH_RPM_MINOR_TICK_rpm      500

/* --- Temperature colours (user, 2026-12-06). Compared in whole degC, the
 *     value as it is shown (rounded), so the colour matches the digits.
 *     "ABOVE" = from the next degree; "FROM" = at that degree and up. --- */
/* Motor (Sevcon TPDO3). Motor guide §3.1: KTY84-130, absolute max 130 degC */
#define DASH_MOTOR_TEMP_WARN_FROM_C       90   /* white <= 89, amber 90..110               */
#define DASH_MOTOR_TEMP_RED_ABOVE_C      110   /* red >= 111 (Sevcon cutback from 110)    */

/* Inverter heatsink (Sevcon TPDO4, 0x5100 4). Sevcon derates from 80 degC (team) */
#define DASH_HEATSINK_TEMP_WARN_ABOVE_C   60   /* white <= 60, amber 61..79               */
#define DASH_HEATSINK_TEMP_RED_FROM_C     80   /* red >= 80                               */

/* Battery (pack NTCs). BAK datasheet: Tcm 45 / Tdm 60 degC, these are stricter */
#define DASH_BATT_TEMP_WARN_ABOVE_C       40   /* white <= 40, amber 41..54               */
#define DASH_BATT_TEMP_RED_FROM_C         55   /* red >= 55                               */

/* --- Cell voltage: BAK INR2170-50D2 datasheet §4 (AMS_BmsConfig.h). Colours only:
 *     BMS_OK (PG10) trips at the 2025 limits 2.70 / 4.30 V (BMS_SAFETY_CELL_*).
 *     CHECK the cell of the 2025 pack (pending decision, README). --- */
#define DASH_CELL_END_OF_DISCHARGE_mV  2500  /* Ude: red at or below                     */
#define DASH_CELL_CHARGE_LIMIT_mV      4200  /* Ucl: amber above                         */
#define DASH_CELL_ABS_MAX_mV           4250  /* Uup: red at or above                     */
#define DASH_CELL_LOW_WARN_mV          3000  /* amber below. ASSUMPTION                  */

/* --- Pack voltage: 28S (AMS_BmsConfig.h) and MotoStudent D.1.1.1 --- */
#define DASH_PACK_SERIES_CELLS          28
#define DASH_PACK_MIN_mV             70000   /* 28 x 2.50 V: red at or below             */
#define DASH_PACK_FULL_mV           117600   /* 28 x 4.20 V: amber above                 */
#define DASH_PACK_REGULATION_MAX_mV 126000   /* D.1.1.1 HV limit: red at or above        */

/* --- Throttle: AMS_Powertrain_Data_t, Sevcon 0x2620 (Q15 -1..1) --- */
#define DASH_THROTTLE_MAX_percent_x10   1000
#define DASH_THROTTLE_MIN_percent_x10  (-1000)  /* full regen                            */

/* --- 12 V battery (PB1): amber <= 10.0 V, red < 9.0 V (user, 2026-12-06) --- */
#define DASH_12V_WARN_mV   10000
#define DASH_12V_LOW_mV     9000

/* --- Shift light --- */
#define DASH_SHIFT_LIGHT_HALF_PERIOD_TICKS  4  /* 60 Hz / 8 = 7.5 Hz flash               */

/* --- Header clock: GPS time (UTC) + this offset = local time in Spain.
 *     1 = winter (CET, last Sunday of October .. last Sunday of March),
 *     2 = summer (CEST). Fixed: change it by hand when the clocks change.
 *     The SD file names and the log stay in UTC. --- */
#define DASH_LOCAL_UTC_OFFSET_h  1

/* --- Rider alerts (header banner, user 2026-12-06): an alert stays on at
 *     least this long after its cause is gone, so it does not flicker. --- */
#define DASH_ALERT_MIN_SHOW_TICKS  180   /* 3 s at 60 fps */

#endif // DASHBOARDLIMITS_HPP
