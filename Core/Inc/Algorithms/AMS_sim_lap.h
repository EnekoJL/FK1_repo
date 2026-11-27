/**
 * @file    AMS_sim_lap.h
 * @brief   Simulated riding session for the bench (pure, host-tested).
 *
 *          BENCH ONLY (FEATURE_SIM_DATA_ENABLE, AMS_task_config.h): invents a
 *          plausible session so the dashboard, the SD log and the PC decoder
 *          can be checked end to end with nothing connected. Nothing here is
 *          a model of the real bike: values only have to look like a session.
 *
 *          Adapted copy of AMS_GitHub's AMS_sim_lap (removed there in
 *          5fc9c43, 2026-11-13) for Testing_FK1:
 *          - Lap of SIM_LAP_LENGTH_M around Circuito FK1 (placeholder shape
 *            and length until docs/circuit/FK1.md has the real data):
 *            SIM_BRAKING_ZONES cycles per lap of a smooth acceleration then
 *            a short hard braking, SIM_SPEED_MIN_KMH … SIM_SPEED_MAX_KMH.
 *          - Powertrain with the same physics as the GUI demo
 *            (TouchGFX/gui/src/model/DemoDataSource.cpp): one gear ratio,
 *            torque from the throttle, Kt 0.22 Nm/A, efficiency 92 %.
 *          - Battery 28S: open-circuit voltage from SOC, sag with the
 *            current, a fixed spread per cell; 5 pack NTCs warm with I².
 *          - IVT-S current sign as the GUI demo: negative = discharging.
 *          - ADC: only what Testing_FK1 measures (12 V on PB1, VDDA, MCU
 *            temperature); every other ADC field is left as the caller had it.
 *          - GPS always has a fix; date fixed to 2026-01-01 so SD files made
 *            in simulation are named 20260101_HHMMSS.bin (easy to spot).
 *
 *          State is owned by the caller (AMS_Sim_Task); every function is
 *          deterministic for the same inputs.
 */
#ifndef ALGORITHMS_AMS_SIM_LAP_H_
#define ALGORITHMS_AMS_SIM_LAP_H_

#include <stdint.h>
#include "AMS_DataStructs.h"

#define SIM_LAP_LENGTH_M       2000.0f   /**< placeholder (docs/circuit/FK1.md: TODO) */
#define SIM_SPEED_MIN_KMH        60.0f   /**< corner apex */
#define SIM_SPEED_MAX_KMH       125.0f   /**< end of each straight (peak braking ~1 g) */
#define SIM_BRAKING_ZONES          8u    /**< accelerate / brake cycles per lap */
#define SIM_ACCEL_FRACTION       0.70f   /**< share of each cycle's distance spent accelerating */
#define SIM_TRACK_LAT_UDEG   41470000    /**< near Circuito FK1 (Villaverde de Medina), not surveyed */
#define SIM_TRACK_LON_UDEG   (-4990000)
#define SIM_UTC_START_S       36000u     /**< 10:00:00 UTC */
#define SIM_DATE_YEAR          2026u
#define SIM_DATE_MONTH            1u
#define SIM_DATE_DAY              1u
#define SIM_SOC_START          0.95f
#define SIM_PACK_CAPACITY_AH   40.0f
#define SIM_RPM_PER_KMH        (1000.0f / 24.0f)  /**< GUI demo ratio: 6800 rpm ~ 163 km/h */
#define SIM_TORQUE_MAX_NM      60.0f   /**< 100 % throttle */
#define SIM_REGEN_TORQUE_NM    15.0f   /**< under hard braking */
#define SIM_KT_NM_PER_A        0.22f
#define SIM_EFFICIENCY         0.92f

typedef struct {
    uint32_t ui32_time_ms;     /**< simulated time since vd_SimLap_Init() */
    uint32_t ui32_laps;        /**< completed laps */
    float    f_lap_pos;        /**< 0 … 1 along the lap */
    float    f_speed_kmh;
    float    f_accel_ms2;      /**< > 0 accelerating, < 0 braking */
    float    f_throttle;       /**< 0 … 1 */
    float    f_torque_Nm;      /**< actual motor torque, < 0 = regen */
    float    f_pack_current_A; /**< > 0 = discharging (battery side) */
    float    f_charge_As;      /**< IVT-S charge counter, as the sensor counts it (discharge < 0) */
    float    f_soc;            /**< 0 … 1 */
    float    f_pack_temp_C;
    float    f_motor_temp_C;
} SimLapState_t;

/** @brief Session start: pit lane, cold bike, SOC 95 %. NULL ignored. */
void vd_SimLap_Init(SimLapState_t *p_state);

/** @brief Advances the session by ui32_dt_ms (0 = no change; capped at 1 s). NULL ignored. */
void vd_SimLap_Step(SimLapState_t *p_state, uint32_t ui32_dt_ms);

/**
 * @brief Testing_FK1 ADC fields (12 V pin mV, VDDA, MCU temperature) and the
 *        vehicle values derived from them by the real vd_Sensors_CalcVehicleSignals().
 *        The other ADC fields are left untouched. NULL ignored.
 */
void vd_SimLap_FillAdc(const SimLapState_t *p_state, AMS_ADC_Data_t *p_adc, Vehicle_Data_t *p_vehicle);

/** @brief GPS domain: always a fix, counters 0, ticks = ui32_now_ms. NULL ignored. */
void vd_SimLap_FillGps(const SimLapState_t *p_state, uint32_t ui32_now_ms, GPS_Data_t *p_gps);

/**
 * @brief BMS domain as AMS_BMS_Task fills it on Testing_FK1: 28 cells,
 *        5 pack NTCs, balance / critical NTC = BMS_NTC_ERROR_SENTINEL_cC,
 *        current and SOC 0 (no producer on the real BMS either), no faults,
 *        cell_stats by the real vd_CellStats_Compute(). NULL ignored.
 */
void vd_SimLap_FillBms(const SimLapState_t *p_state, AMS_BMS_Data_t *p_bms);

/**
 * @brief The values the Sevcon would send (TPDO1..4 fields, firmware units).
 *        ui8_tpdo_seen_mask is left 0: the CAN parser sets it. NULL ignored.
 */
void vd_SimLap_FillPowertrain(const SimLapState_t *p_state, AMS_Powertrain_Data_t *p_pt);

/** @brief IVT-S results: pack current (mA, discharge < 0), shunt temperature (cC), charge (As). NULL ignored. */
void vd_SimLap_FillIvt(const SimLapState_t *p_state, int32_t *p_current_mA, int16_t *p_temp_cC, int32_t *p_charge_As);

/** @brief Loaded pack voltage (sum of the 28 simulated cells), mV. 0 for NULL. */
uint32_t ui32_SimLap_PackVoltage_mV(const SimLapState_t *p_state);

#endif /* ALGORITHMS_AMS_SIM_LAP_H_ */
