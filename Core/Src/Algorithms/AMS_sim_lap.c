/**
 * @file    AMS_sim_lap.c
 * @brief   Simulated riding session. See AMS_sim_lap.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_sim_lap.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "AMS_DataTypes.h"
#include "Algorithms/AMS_cell_stats.h"
#include "Algorithms/AMS_sensors.h"

#define PRV_TWO_PI            6.28318531f
#define PRV_TRACK_RADIUS_M    376.0f     /* ~SIM_LAP_LENGTH_M around with the shape below */
#define PRV_M_PER_DEG_LAT     111320.0f
#define PRV_COS_TRACK_LAT     0.7495f    /* cos(41.47 deg) */
#define PRV_PACK_TEMP_TAU_S   300.0f
#define PRV_MOTOR_TEMP_TAU_S  120.0f
#define PRV_CELL_OCV_EMPTY_MV 3300.0f    /* cell open-circuit voltage at SOC 0 */
#define PRV_CELL_OCV_SPAN_MV  850.0f     /* … plus this at SOC 1 */
#define PRV_CELL_SAG_MOHM     1.0f       /* one series group */
#define PRV_BRAKE_FULL_MS2    9.0f       /* braking that gives full regen torque */
#define PRV_MAX_STEP_MS       1000u

static float prv_clamp(float f_value, float f_min, float f_max)
{
    return (f_value < f_min) ? f_min : ((f_value > f_max) ? f_max : f_value);
}

/** Speed profile along the lap: SIM_BRAKING_ZONES cycles, each a long smooth
 *  acceleration (SIM_ACCEL_FRACTION of its distance) then a short hard braking. */
static float prv_speed_at(float f_pos)
{
    const float f_cycles = f_pos * (float)SIM_BRAKING_ZONES;
    const float f_u = f_cycles - floorf(f_cycles);                  /* 0 … 1 within the cycle */
    const float f_swing = SIM_SPEED_MAX_KMH - SIM_SPEED_MIN_KMH;
    if (f_u < SIM_ACCEL_FRACTION) {
        const float f_s = f_u / SIM_ACCEL_FRACTION;
        return SIM_SPEED_MIN_KMH + f_swing * 0.5f * (1.0f - cosf(0.5f * PRV_TWO_PI * f_s));
    }
    const float f_s = (f_u - SIM_ACCEL_FRACTION) / (1.0f - SIM_ACCEL_FRACTION);
    return SIM_SPEED_MAX_KMH - f_swing * 0.5f * (1.0f - cosf(0.5f * PRV_TWO_PI * f_s));
}

static float prv_rpm(const SimLapState_t *p_state)
{
    return p_state->f_speed_kmh * SIM_RPM_PER_KMH;
}

static float prv_cell_ocv_mV(const SimLapState_t *p_state)
{
    return PRV_CELL_OCV_EMPTY_MV + PRV_CELL_OCV_SPAN_MV * p_state->f_soc;
}

/** Cell i (series group) under the present current: OCV - sag + fixed spread. */
static uint16_t prv_cell_mV(const SimLapState_t *p_state, uint32_t ui32_i)
{
    const float f_spread_mV = (float)((int32_t)((ui32_i * 37u) % 21u) - 10);   /* -10 … +10 mV, fixed */
    const float f_sag_mV = p_state->f_pack_current_A * PRV_CELL_SAG_MOHM;
    return (uint16_t)lroundf(prv_cell_ocv_mV(p_state) - f_sag_mV + f_spread_mV);
}

void vd_SimLap_Init(SimLapState_t *p_state)
{
    if (p_state == NULL) {
        return;
    }
    (void)memset(p_state, 0, sizeof(*p_state));
    p_state->f_speed_kmh    = prv_speed_at(0.0f);
    p_state->f_soc          = SIM_SOC_START;
    p_state->f_pack_temp_C  = 24.0f;
    p_state->f_motor_temp_C = 24.0f;
}

void vd_SimLap_Step(SimLapState_t *p_state, uint32_t ui32_dt_ms)
{
    if ((p_state == NULL) || (ui32_dt_ms == 0u)) {
        return;
    }
    const uint32_t ui32_step_ms = (ui32_dt_ms > PRV_MAX_STEP_MS) ? PRV_MAX_STEP_MS : ui32_dt_ms;
    const float f_dt_s = (float)ui32_step_ms / 1000.0f;
    p_state->ui32_time_ms += ui32_step_ms;

    /* Motion along the lap */
    const float f_old_speed = p_state->f_speed_kmh;
    p_state->f_lap_pos += (f_old_speed / 3.6f) * f_dt_s / SIM_LAP_LENGTH_M;
    if (p_state->f_lap_pos >= 1.0f) {
        p_state->f_lap_pos -= 1.0f;
        p_state->ui32_laps++;
    }
    p_state->f_speed_kmh = prv_speed_at(p_state->f_lap_pos);
    p_state->f_accel_ms2 = ((p_state->f_speed_kmh - f_old_speed) / 3.6f) / f_dt_s;

    /* Rider: throttle while accelerating, regen torque while braking */
    if (p_state->f_accel_ms2 > 0.0f) {
        p_state->f_throttle  = prv_clamp(0.25f + p_state->f_accel_ms2 / 6.0f, 0.0f, 1.0f);
        p_state->f_torque_Nm = p_state->f_throttle * SIM_TORQUE_MAX_NM;
    } else {
        p_state->f_throttle  = 0.0f;
        p_state->f_torque_Nm = -SIM_REGEN_TORQUE_NM * prv_clamp(-p_state->f_accel_ms2 / PRV_BRAKE_FULL_MS2, 0.0f, 1.0f);
    }

    /* Battery side: electrical power / open-circuit pack voltage */
    const float f_mech_W = p_state->f_torque_Nm * prv_rpm(p_state) * (PRV_TWO_PI / 60.0f);
    const float f_elec_W = (f_mech_W > 0.0f) ? (f_mech_W / SIM_EFFICIENCY) : (f_mech_W * SIM_EFFICIENCY);
    const float f_pack_ocv_V = prv_cell_ocv_mV(p_state) * (float)BMS_TOTAL_CELLS / 1000.0f;
    p_state->f_pack_current_A = f_elec_W / f_pack_ocv_V;

    p_state->f_soc = prv_clamp(p_state->f_soc - (p_state->f_pack_current_A * f_dt_s) / (SIM_PACK_CAPACITY_AH * 3600.0f),
                               0.0f, 1.0f);
    p_state->f_charge_As -= p_state->f_pack_current_A * f_dt_s;

    /* Temperatures: first order toward a load-dependent target */
    const float f_i_rel = p_state->f_pack_current_A / 300.0f;
    const float f_pack_target_C = 24.0f + 20.0f * f_i_rel * f_i_rel;
    p_state->f_pack_temp_C += (f_pack_target_C - p_state->f_pack_temp_C) * (f_dt_s / PRV_PACK_TEMP_TAU_S);
    const float f_motor_target_C = 35.0f + 50.0f * (fabsf(p_state->f_torque_Nm) / SIM_TORQUE_MAX_NM);
    p_state->f_motor_temp_C += (f_motor_target_C - p_state->f_motor_temp_C) * (f_dt_s / PRV_MOTOR_TEMP_TAU_S);
}

void vd_SimLap_FillAdc(const SimLapState_t *p_state, AMS_ADC_Data_t *p_adc, Vehicle_Data_t *p_vehicle)
{
    if ((p_state == NULL) || (p_adc == NULL) || (p_vehicle == NULL)) {
        return;
    }
    const float f_t_s = (float)p_state->ui32_time_ms / 1000.0f;
    const float f_battery_mV = 13400.0f - 400.0f * p_state->f_throttle;
    p_adc->ui32_vdda_actual_mV  = (uint32_t)(3300.0f + 5.0f * sinf(f_t_s / 7.0f));
    p_adc->ui32_voltage_adc1_mV = (uint32_t)(f_battery_mV * 27.0f / 127.0f + 0.5f);   /* (10K + 2.7K) / 2.7K divider */
    p_adc->i32_mcu_temp_cC      = (int32_t)(3800.0f + 300.0f * sinf(f_t_s / 90.0f));
    vd_Sensors_CalcVehicleSignals(p_adc, p_vehicle);
}

void vd_SimLap_FillGps(const SimLapState_t *p_state, uint32_t ui32_now_ms, GPS_Data_t *p_gps)
{
    if ((p_state == NULL) || (p_gps == NULL)) {
        return;
    }
    (void)memset(p_gps, 0, sizeof(*p_gps));
    /* Closed track: r(theta) = R (1 + 0.25 cos 3 theta), squashed north-south. */
    const float f_theta = PRV_TWO_PI * p_state->f_lap_pos;
    const float f_r = PRV_TRACK_RADIUS_M * (1.0f + 0.25f * cosf(3.0f * f_theta));
    const float f_east_m  = f_r * cosf(f_theta);
    const float f_north_m = 0.6f * f_r * sinf(f_theta);
    /* Direction of travel = derivative of the position along theta. */
    const float f_dr = -0.75f * PRV_TRACK_RADIUS_M * sinf(3.0f * f_theta);
    const float f_de = f_dr * cosf(f_theta) - f_r * sinf(f_theta);
    const float f_dn = 0.6f * (f_dr * sinf(f_theta) + f_r * cosf(f_theta));
    float f_course_deg = atan2f(f_de, f_dn) * (360.0f / PRV_TWO_PI);
    if (f_course_deg < 0.0f) {
        f_course_deg += 360.0f;
    }

    p_gps->b_fix_valid        = true;
    p_gps->i32_latitude_udeg  = SIM_TRACK_LAT_UDEG + (int32_t)lroundf(f_north_m / PRV_M_PER_DEG_LAT * 1.0e6f);
    p_gps->i32_longitude_udeg = SIM_TRACK_LON_UDEG +
                                (int32_t)lroundf(f_east_m / (PRV_M_PER_DEG_LAT * PRV_COS_TRACK_LAT) * 1.0e6f);
    p_gps->i32_vel_kmh_x1000  = (int32_t)lroundf(p_state->f_speed_kmh * 1000.0f);
    p_gps->ui16_course_cdeg   = (uint16_t)((uint32_t)lroundf(f_course_deg * 100.0f) % 36000u);

    const uint32_t ui32_utc_ms = (SIM_UTC_START_S * 1000u + p_state->ui32_time_ms) % 86400000u;
    p_gps->ui8_hour         = (uint8_t)(ui32_utc_ms / 3600000u);
    p_gps->ui8_minute       = (uint8_t)((ui32_utc_ms / 60000u) % 60u);
    p_gps->ui8_second       = (uint8_t)((ui32_utc_ms / 1000u) % 60u);
    p_gps->ui16_millisecond = (uint16_t)(ui32_utc_ms % 1000u);
    p_gps->ui8_day          = (uint8_t)SIM_DATE_DAY;
    p_gps->ui8_month        = (uint8_t)SIM_DATE_MONTH;
    p_gps->ui16_year        = (uint16_t)SIM_DATE_YEAR;
    p_gps->ui32_last_fix_tick_ms = ui32_now_ms;
    p_gps->ui32_last_tick_ms     = ui32_now_ms;
}

void vd_SimLap_FillBms(const SimLapState_t *p_state, AMS_BMS_Data_t *p_bms)
{
    if ((p_state == NULL) || (p_bms == NULL)) {
        return;
    }
    (void)memset(p_bms, 0, sizeof(*p_bms));
    uint32_t ui32_pack_mV = 0u;
    for (uint32_t ui32_i = 0u; ui32_i < BMS_TOTAL_CELLS; ui32_i++) {
        p_bms->ui16_cell_mV[ui32_i] = prv_cell_mV(p_state, ui32_i);
        ui32_pack_mV += p_bms->ui16_cell_mV[ui32_i];
    }
    for (uint32_t ui32_i = 0u; ui32_i < BMS_NTC_PACK_COUNT; ui32_i++) {
        const float f_offset_C = 0.4f * (float)((int32_t)((ui32_i * 13u) % 7u) - 3);
        p_bms->i16_pack_ntc_cC[ui32_i] = (int16_t)lroundf((p_state->f_pack_temp_C + f_offset_C) * 100.0f);
    }
    /* As the real AMS_BMS_Task on Testing_FK1 (AMS_bms_calc.c): no balance /
     * critical NTC on the 2025 board, no current / SOC producer yet. */
    p_bms->i16_balance_ntc_cC   = BMS_NTC_ERROR_SENTINEL_cC;
    p_bms->i16_critical_ntc_cC  = BMS_NTC_ERROR_SENTINEL_cC;
    p_bms->ui32_pack_voltage_mV = ui32_pack_mV;
    vd_CellStats_Compute(p_bms->ui16_cell_mV, (uint8_t)BMS_TOTAL_CELLS, &p_bms->cell_stats);
}

void vd_SimLap_FillPowertrain(const SimLapState_t *p_state, AMS_Powertrain_Data_t *p_pt)
{
    if ((p_state == NULL) || (p_pt == NULL)) {
        return;
    }
    (void)memset(p_pt, 0, sizeof(*p_pt));
    const float f_rpm = prv_rpm(p_state);
    const float f_demand_Nm = (p_state->f_throttle > 0.0f) ? (p_state->f_throttle * SIM_TORQUE_MAX_NM)
                                                           : p_state->f_torque_Nm;
    const float f_target_id_A = (f_rpm > 4500.0f) ? (-(f_rpm - 4500.0f) * 0.04f) : 0.0f;   /* field weakening */
    const float f_iq_A = p_state->f_torque_Nm / SIM_KT_NM_PER_A;

    /* TPDO1 */
    p_pt->i32_target_id_mA = (int32_t)lroundf(f_target_id_A * 1000.0f);
    p_pt->i32_target_iq_mA = (int32_t)lroundf(f_demand_Nm / SIM_KT_NM_PER_A * 1000.0f);
    p_pt->i32_id_mA        = p_pt->i32_target_id_mA;
    p_pt->i32_iq_mA        = (int32_t)lroundf(f_iq_A * 1000.0f);
    /* TPDO2 */
    p_pt->i32_inverter_rpm      = (int32_t)lroundf(f_rpm);
    p_pt->i32_torque_demand_mNm = (int32_t)lroundf(f_demand_Nm * 1000.0f);
    p_pt->i32_actual_torque_mNm = (int32_t)lroundf(p_state->f_torque_Nm * 1000.0f);
    /* TPDO3 */
    p_pt->ui32_battery_voltage_mV         = ui32_SimLap_PackVoltage_mV(p_state) - 300u;   /* cable drop */
    p_pt->i32_motor_current_rms_mA        = (int32_t)lroundf(fabsf(f_iq_A) * 1000.0f);
    p_pt->i32_inverter_battery_current_mA = (int32_t)lroundf(p_state->f_pack_current_A * 980.0f);   /* its estimate, 2 % low */
    p_pt->i32_motor_temp_cC               = (int32_t)lroundf(p_state->f_motor_temp_C * 100.0f);
    /* TPDO4 */
    p_pt->i32_ud_mV                = (int32_t)lroundf(-f_iq_A * 25.0f);
    p_pt->i32_uq_mV                = (int32_t)lroundf(f_rpm * 9.0f);                    /* back-EMF ~ speed */
    p_pt->i16_throttle_percent_x10 = (int16_t)lroundf(p_state->f_throttle * 1000.0f);
    /* Heatsink: follows the motor, a bit cooler (no own thermal state) */
    p_pt->i32_heatsink_temp_cC     = (int32_t)lroundf((25.0f + 0.7f * (p_state->f_motor_temp_C - 24.0f)) * 100.0f);
}

void vd_SimLap_FillIvt(const SimLapState_t *p_state, int32_t *p_current_mA, int16_t *p_temp_cC, int32_t *p_charge_As)
{
    if ((p_state == NULL) || (p_current_mA == NULL) || (p_temp_cC == NULL) || (p_charge_As == NULL)) {
        return;
    }
    *p_current_mA = (int32_t)lroundf(-p_state->f_pack_current_A * 1000.0f);   /* discharge < 0 (GUI demo convention) */
    *p_temp_cC    = (int16_t)lroundf((p_state->f_pack_temp_C + 2.0f) * 100.0f);
    *p_charge_As  = (int32_t)lroundf(p_state->f_charge_As);
}

uint32_t ui32_SimLap_PackVoltage_mV(const SimLapState_t *p_state)
{
    if (p_state == NULL) {
        return 0u;
    }
    uint32_t ui32_pack_mV = 0u;
    for (uint32_t ui32_i = 0u; ui32_i < BMS_TOTAL_CELLS; ui32_i++) {
        ui32_pack_mV += prv_cell_mV(p_state, ui32_i);
    }
    return ui32_pack_mV;
}
