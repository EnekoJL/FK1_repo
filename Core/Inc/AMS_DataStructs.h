/**
 * @file    AMS_DataStructs.h
 * @brief   Data structures for the AMS project.
 *          Contains all application-layer typedef struct and typedef enum types
 *          (Vehicle_Data_t, AMS_ADC_Data_t, etc.).
 *
 *          For constants and macros, use AMS_DataTypes.h.
 */

#ifndef AMS_DATASTRUCTS_H_
#define AMS_DATASTRUCTS_H_

#include <stdint.h>
#include <stdbool.h>
#include "AMS_BmsConfig.h"   /* BMS geometry, NTC counts, cell limits */

/* =========== SYSTEM DATA STRUCTURES =========== */

/**
 * @brief Hardware data structure (raw and calibrated ADC values).
 *
 * --- Raw fields (written by DMA callbacks, volatile) ---
 *   ui16_adc1_filtered_raw     : CH9  averaged count  (12V battery sense)
 *   ui16_temp_sensor_raw       : CH18 averaged count  (MCU junction temperature)
 *   ui16_vrefint_raw           : CH17 averaged count  (internal bandgap reference)
 *   ui16_adc2_ch1_filtered_raw : ADC2 CH12 averaged   (suspension sensor 1)
 *   ui16_adc2_ch2_filtered_raw : ADC2 CH13 averaged   (suspension sensor 2)
 *   ui16_coolant_inlet_raw     : ADC1 CH14 averaged   (coolant inlet NTC, PC4)
 *   ui16_coolant_outlet_raw    : ADC1 CH15 averaged   (coolant outlet NTC, PC5)
 *   ui16_pump_pot_raw          : ADC2 CH4  averaged   (coolant pump speed pot, PA4)
 *
 * --- Computed fields (written by Algorithms layer, NOT volatile) ---
 *   ui32_vdda_actual_mV        : Actual board VDD in millivolts (derived from VREFINT)
 *   ui32_voltage_adc1_mV       : Battery sense in millivolts (VDD-compensated)
 *   ui32_voltage_adc2_ch1_mV   : Suspension 1 in millivolts  (VDD-compensated)
 *   ui32_voltage_adc2_ch2_mV   : Suspension 2 in millivolts  (VDD-compensated)
 *   ui32_coolant_inlet_mV      : Coolant inlet NTC divider in millivolts (°C: Backlog I4)
 *   ui32_coolant_outlet_mV     : Coolant outlet NTC divider in millivolts
 *   ui32_pump_pot_mV           : Pump speed pot in millivolts (VDD-compensated)
 *   i32_mcu_temp_cC            : MCU temperature in centi-°C (e.g. 2547 = 25.47 °C)
 *   i16_coolant_inlet_cC / _outlet_cC : coolant temperature in centi-°C
 *                                (GE-1935 NTC, Steinhart-Hart, AMS_coolant_calc.c);
 *                                COOLANT_TEMP_ERROR_cC = open / short / out of range,
 *                                also the value before the first ADC data
 *   i16_coolant_delta_cC       : outlet - inlet (error if either is invalid)
 */
typedef struct {
    /* --- Raw ADC1 scan results (filled by DMA interrupt callback) --- */
    volatile uint16_t ui16_adc1_filtered_raw;     /* CH9  Rank1: 12V battery sense  */
    volatile uint16_t ui16_temp_sensor_raw;       /* CH18 Rank2: MCU temperature    */
    volatile uint16_t ui16_vrefint_raw;           /* CH17 Rank3: VREFINT bandgap    */

    /* --- Raw ADC2 scan results (filled by DMA interrupt callback) --- */
    volatile uint16_t ui16_adc2_ch1_filtered_raw; /* CH12: suspension sensor 1      */
    volatile uint16_t ui16_adc2_ch2_filtered_raw; /* CH13: suspension sensor 2      */
    volatile uint16_t ui16_pump_pot_raw;          /* CH4:  coolant pump speed pot   */

    /* --- Raw ADC1 ranks 4-5 (coolant NTC dividers) --- */
    volatile uint16_t ui16_coolant_inlet_raw;     /* CH14: coolant inlet NTC        */
    volatile uint16_t ui16_coolant_outlet_raw;    /* CH15: coolant outlet NTC       */

    /* --- Computed values (filled by AMS_ADC_Task via AMS_sensors.h and,
     *     for the coolant cC fields, AMS_coolant_calc.h) --- */
    uint32_t ui32_vdda_actual_mV;      /* Actual VDD derived from VREFINT (mV)   */
    uint32_t ui32_voltage_adc1_mV;     /* 12V sense voltage, VDD-compensated (mV) */
    uint32_t ui32_voltage_adc2_ch1_mV; /* Suspension 1 voltage, compensated (mV) */
    uint32_t ui32_voltage_adc2_ch2_mV; /* Suspension 2 voltage, compensated (mV) */
    uint32_t ui32_coolant_inlet_mV;    /* Coolant inlet divider, compensated (mV) */
    uint32_t ui32_coolant_outlet_mV;   /* Coolant outlet divider, compensated (mV)*/
    uint32_t ui32_pump_pot_mV;         /* Pump speed pot, compensated (mV)       */
    int32_t  i32_mcu_temp_cC;          /* MCU junction temp in centi-°C           */
    int16_t  i16_coolant_inlet_cC;     /* Coolant inlet temperature (cC)         */
    int16_t  i16_coolant_outlet_cC;    /* Coolant outlet temperature (cC)        */
    int16_t  i16_coolant_delta_cC;     /* Outlet - inlet (cC)                    */
} AMS_ADC_Data_t;

/**
 * @brief Application data structure (physical quantities as integers).
 *        Represents the current physical state of the motorbike.
 */
typedef struct {
    uint32_t ui32_battery_12v_mV;       /* Battery voltage in millivolts (e.g. 12500 = 12.5 V) */
    uint32_t ui32_susp_travel_1_dmm;    /* Suspension travel in tenths of mm (e.g. 1452 = 145.2 mm) */
    uint32_t ui32_susp_travel_2_dmm;    /* Suspension travel in tenths of mm (e.g. 485 = 48.5 mm) */
} Vehicle_Data_t;

/**
 * @brief Powertrain data received from the Sevcon Gen4 inverter via CAN2
 *        (TPDO1..4: 0x181, 0x281, 0x381, 0x481 — see docs/architecture/CAN_Protocol.md).
 *        Split out from Vehicle_Data_t so it has its own single writer
 *        (AMS_CAN_Task) — see docs/architecture/Data_Broker.md's one-writer-per-struct
 *        rule. Previously inverter_rpm lived inside Vehicle_Data_t, which also
 *        has ADC as a writer; a CAN write landing between ADC's read and
 *        write-back could get silently discarded (lost-update race).
 *
 *        All signals are stored in fixed-point integer units for arithmetic
 *        operations (no float in the CAN parser).
 */
typedef struct {
    /* TPDO1 (0x181): d-q axis currents (raw scale 0.0625 A = 62.5 mA/LSB) */
    int32_t  i32_target_id_mA;            /* Target d-axis current (mA, 0x4600 5) */
    int32_t  i32_target_iq_mA;            /* Target q-axis current (mA, 0x4600 6) */
    int32_t  i32_id_mA;                   /* Measured d-axis current (mA, 0x4600 7) */
    int32_t  i32_iq_mA;                   /* Measured q-axis current (mA, 0x4600 8) */

    /* TPDO2 (0x281): speed & torque */
    int32_t  i32_inverter_rpm;            /* Motor velocity (RPM, 0x606C 0, int32) */
    int32_t  i32_torque_demand_mNm;       /* Torque demand (mNm, 0x4602 11, scale 0.0625 Nm) */
    int32_t  i32_actual_torque_mNm;       /* Actual motor torque (mNm, 0x4602 12, scale 0.0625 Nm) */

    /* TPDO3 (0x381): battery, motor current & temperature */
    uint32_t ui32_battery_voltage_mV;     /* Battery voltage (mV, 0x4602 17, uint16, scale 0.0625 V) */
    int32_t  i32_motor_current_rms_mA;    /* Motor RMS current (mA, 0x6078 0, scale 1 A) */
    int32_t  i32_inverter_battery_current_mA; /* Battery current as the inverter measures it (mA, 0x5100 2, scale 0.0625 A).
                                              * The pack current of record is the IVT-S (AMS_PackCurrent_Data_t). */
    int32_t  i32_motor_temp_cC;           /* Motor temperature (centi-C, 0x4600 3, scale 1 C) */

    /* TPDO4 (0x481): d-q voltages, throttle & heatsink temperature */
    int32_t  i32_ud_mV;                   /* Direct-axis voltage (mV, 0x4600 9, scale 0.0625 V) */
    int32_t  i32_uq_mV;                   /* Quadrature-axis voltage (mV, 0x4600 10, scale 0.0625 V) */
    int16_t  i16_throttle_percent_x10;    /* Throttle (-1000..+1000 tenths of %, 0x2620 0, Q15 [-1..1]) */
    int32_t  i32_heatsink_temp_cC;        /* Heatsink / inverter temperature (centi-C, 0x5100 4, int8, scale 1 C; whole degrees) */

    /* Which TPDOs have arrived at least once (CAN_SEVCON_SEEN_TPDOn bits,
     * AMS_CanConfig.h). A field whose TPDO bit is 0 was never received: its
     * 0 is not a reading. The domain freshness flag only says that SOME
     * TPDO arrived recently. */
    uint8_t  ui8_tpdo_seen_mask;
} AMS_Powertrain_Data_t;

/**
 * @brief Pack current from the Isabellenhütte IVT-S shunt sensor (CAN2 —
 *        docs/architecture/CAN_Protocol.md §4): current 0x521 every 20 ms,
 *        sensor temperature 0x525 every 1 s, charge counter 0x527 every 100 ms.
 *        This is the pack current of record (the inverter's
 *        i32_inverter_battery_current_mA is only its own estimate).
 *        Single writer: AMS_CAN_Task. Published on every CURRENT frame, so the
 *        Broker freshness follows the current; temperature and charge ride
 *        along with the next current frame (<= 20 ms later).
 *
 *        Sign: as the sensor sends it. Which direction is positive (charge /
 *        discharge) depends on how the shunt is mounted: fixed by board test E-2.
 */
typedef struct {
    int32_t  i32_pack_current_mA;    /* IVT_Msg_Result_I, mA (datasheet 8.2) */
    uint8_t  ui8_state_bits;         /* CAN_IVT_STATE_* of the last current frame (AMS_CanConfig.h) */
    bool     b_overcurrent;          /* CAN_IVT_STATE_OVERCURRENT */
    bool     b_result_invalid;       /* CAN_IVT_STATE_RESULT_INVALID: do not trust this value */
    bool     b_measurement_error;    /* CAN_IVT_STATE_ANY_MEAS_ERROR */
    bool     b_system_error;         /* CAN_IVT_STATE_SYSTEM_ERROR: sensor function not ensured */
    uint32_t ui32_frames_rx;         /* current frames received since boot */
    uint32_t ui32_frames_lost;       /* gaps in the current's 4-bit message counter since boot */
    uint8_t  ui8_last_counter;       /* message counter of the last current frame (0..15) */
    int32_t  i32_charge_As;          /* IVT_Msg_Result_As, As, as the sensor counts it (its own
                                      * lifetime counter: use differences, never the absolute value) */
    int16_t  i16_sensor_temp_cC;     /* IVT_Msg_Result_T: shunt temperature inside the sensor, cC */
    uint8_t  ui8_results_seen_mask;  /* CAN_IVT_SEEN_*: which results arrived since boot */
} AMS_PackCurrent_Data_t;

/**
 * @brief GPS data parsed from NMEA sentences (USART6, 115200 baud, DMA idle-line).
 *        Populated by AMS_GPS_Task from $xxRMC only (NEO-M9N configured to
 *        output RMC alone at 10-20 Hz — every other sentence is dropped).
 *
 *        All values are fixed-point integers: exact (no float rounding —
 *        a float latitude only resolves ~0.4 m), no FPU use in the parser,
 *        and the SD CSV logs them verbatim.
 */
typedef struct {
    /* Fix status — true only while RMC status == 'A' (valid / autonomous /
     * differential). 'V' (receiver warning) or a reception timeout -> false. */
    bool     b_fix_valid;

    /* Position — micro-degrees (integer, ×1 000 000), signed */
    int32_t  i32_latitude_udeg;     /* e.g.  43123456 =  43.123456° N (negative = S)  */
    int32_t  i32_longitude_udeg;    /* e.g.   2987654 =   2.987654° E (negative = W)  */

    /* Kinematics */
    int32_t  i32_vel_kmh_x1000;     /* Speed over ground, km/h ×1000 (RMC knots × 1.852) */
    uint16_t ui16_course_cdeg;      /* Course over ground, 0.01° units (0..35999)        */

    /* UTC time */
    uint8_t  ui8_hour;
    uint8_t  ui8_minute;
    uint8_t  ui8_second;
    uint16_t ui16_millisecond;

    /* UTC date */
    uint8_t  ui8_day;
    uint8_t  ui8_month;
    uint16_t ui16_year;             /* Full year, e.g. 2026 */

    /* Reception health and diagnostic counters */
    uint32_t ui32_last_fix_tick_ms;   /* System tick of the last valid ('A') RMC        */
    uint32_t ui32_last_tick_ms;       /* System tick of the last state evaluation       */
    uint32_t ui32_no_fix_duration_ms; /* Cumulative duration spent without fix (ms)     */
    uint32_t ui32_current_no_fix_ms;  /* Duration of current outage (0 if b_fix_valid)  */
    uint32_t ui32_lost_fix_count;     /* Number of transitions from valid to invalid    */
} GPS_Data_t;

/**
 * @brief Telemetry calculated from GPS data.
 *        Populated by AMS_Algorithms_Task.
 */
typedef struct {
    /* --- Session (since boot) --- */
    uint32_t ui32_total_distance_m;
    int32_t  i32_max_vel_kmh_x1000;
    int32_t  i32_avg_vel_kmh_x1000;
    int32_t  i32_max_accel_ms2_x1000;
    int32_t  i32_max_decel_ms2_x1000;

    /* --- Lifetime (survives power cycles) ---
     * baseline (loaded from flash at boot) folded with the session value
     * above. TODO: not yet seeded from flash — flash persistence is
     * parked (no schema for historic stats yet). Until that's wired up, baseline is always 0, so
     * lifetime == session on every boot. See vd_TelemetryCalc_SeedLifetime()
     * in Algorithms/AMS_telemetry_algorithms.h for where seeding will plug
     * in once the schema exists. */
    uint32_t ui32_lifetime_distance_m;
    int32_t  i32_lifetime_max_vel_kmh_x1000;
    int32_t  i32_lifetime_max_accel_ms2_x1000;
    int32_t  i32_lifetime_max_decel_ms2_x1000;
} AMS_Telemetry_Data_t;

/**
 * @brief Derived battery pack statistics — charge moved, thermal extremes,
 *        peak current. Each sub-struct is the published output of exactly
 *        one Algorithms module (AMS_charge_algorithms.c,
 *        AMS_thermal_algorithms.c, AMS_current_algorithms.c respectively —
 *        single responsibility per module, see those files for the math).
 *        This struct only composes their outputs; it contains no math of
 *        its own.
 *
 *        Session fields reset on boot. Lifetime fields are meant to survive
 *        power cycles via flash, but flash persistence is parked
 *        (see AMS_Flash_Record_t) — until it is, lifetime ==
 *        session on every boot, which is a safe default, not a bug.
 *
 *        Written by AMS_Algorithms_Task (current/charge/thermal sections —
 *        see that file's header).
 *          - charge/current: still fold zero in practice — their input,
 *            AMS_BMS_Data_t.i32_pack_current_mA, is still a placeholder
 *            (needs a pack current shunt/Hall sensor, not chosen yet).
 *          - thermal: real as of AMS_BMS_Task existing — folds
 *            AMS_BMS_Data_t.i16_pack_ntc_cC[] (the 10 pack NTCs; the
 *            balancing-area and critical-point NTCs are not cells and stay
 *            out of the cell statistics), written every ~100 ms.
 */
typedef struct {
    uint32_t ui32_session_discharged_mAh;
    uint32_t ui32_session_charged_mAh;
    uint32_t ui32_lifetime_discharged_mAh;  /* baseline + session */
    uint32_t ui32_lifetime_charged_mAh;
} AMS_ChargeStats_t;

typedef struct {
    /* This sample */
    int16_t i16_max_cell_temp_cC;      /* hottest cell right now */
    int16_t i16_min_cell_temp_cC;      /* coldest cell right now */
    int16_t i16_avg_cell_temp_cC;      /* spatial mean across cells right now */
    int16_t i16_delta_temp_cC;         /* max - min across cells right now */
    uint8_t ui8_hottest_cell_id;
    uint8_t ui8_coldest_cell_id;

    /* Session (since boot) */
    int16_t i16_session_max_temp_cC;   /* worst single-cell temp seen */
    int16_t i16_session_max_delta_cC;  /* worst spread seen */
    int16_t i16_session_avg_temp_cC;   /* TIME-average of the spatial mean —
                                         * NOT the same number as
                                         * i16_avg_cell_temp_cC above, which
                                         * is a snapshot. Name them apart in
                                         * any CSV/dashboard. */
} AMS_ThermalStats_t;

/**
 * @brief Lowest / highest / mean cell voltage of one BMS reading (28 series
 *        groups). Computed by Algorithms/AMS_cell_stats.c, published by
 *        AMS_BMS_Task inside AMS_BMS_Data_t.cell_stats. All 28 voltages are
 *        in AMS_BMS_Data_t.ui16_cell_mV[] and in the SD log, so any other
 *        dispersion figure (delta, std dev...) can be computed afterwards.
 */
typedef struct {
    uint16_t ui16_min_mV;
    uint16_t ui16_max_mV;
    uint16_t ui16_mean_mV;           /* rounded */
    uint8_t  ui8_min_cell_id;
    uint8_t  ui8_max_cell_id;
} AMS_CellVoltageStats_t;

typedef struct {
    uint32_t ui32_session_max_discharge_mA;
    uint32_t ui32_session_max_charge_mA;
    uint32_t ui32_lifetime_max_discharge_mA;  /* MAX(baseline, session) */
} AMS_CurrentStats_t;

typedef struct {
    AMS_ChargeStats_t   charge;
    AMS_ThermalStats_t  thermal;        /* over the 10 pack NTCs only */
    AMS_CurrentStats_t  current;
} AMS_BatteryStats_Data_t;

/* LTC6813 pack geometry — 2 ICs daisy-chained on SPI2, real pack is 14
 * series cells per IC (28 total, confirmed with the team), 8 usable NTC
 * channels each. BMS_CELLS_PER_IC=14 assumes the 14 wired cells are on
 * the LOW channels (C1-C14) of each IC's 18-channel front end — the
 * vendor driver always samples and reports all 18 (the LTC6813 hardware
 * has no concept of "channel not wired"; num_cv_reg=6 registers * 3
 * channels = 18 is fixed by the chip's SPI protocol, not configurable),
 * this project's own driver (AMS_bms_driver.c) just only flattens/uses
 * the first 14 of the vendor's 18 raw c_codes[] slots into
 * AMS_BMS_Data_t.ui16_cell_mV[] — if the real wiring instead skips
 * channels or uses a different 14, this constant alone isn't enough and
 * the driver's flatten loop needs a real channel map, not just a count.
 * Cross-confirmed independently: Drivers_Vendor/LTC681x_LTC6813/LTC6813.c's
 * LTC6813_init_reg_limits() (a vendor function, but already customized —
 * an untouched Analog Devices default would be 18, not 14) hardcodes
 * ic_reg.cell_channels = 14 for exactly this reason. This project's
 * BMS_CELLS_PER_IC doesn't read that runtime struct field (it can't —
 * this macro sizes a compile-time array, ic_reg.cell_channels is a
 * runtime value set after LTC6813_init_reg_limits() runs), so the two
 * are two independent constants that happen to agree, not one shared
 * source of truth — if this ever needs to change, check both.
 * The vendor library's aux register layout is GPIO1-5 at a_codes[0..4],
 * REF2 at a_codes[5] (not a sensor, skipped), GPIO6-8 at a_codes[6..8] —
 * 8 usable channels total, unrelated to cell count. GPIO9 exists on the
 * physical LTC6813 but has no slot in the vendor library's a_codes[9], so
 * it's unreachable through this driver.
 * Ported from a since-deleted prototype project's spi_stm32f4.c
 * (TOTAL_IC=2; that project's own print_cells() looped on this same
 * vendor-set cell_channels=14, so it didn't actually use all 18 either —
 * see docs/Tasks/AMS_BMS_Task/README.md). */
/* BMS_TOTAL_IC, BMS_CELLS_PER_IC, BMS_TOTAL_CELLS and the NTC counts and
 * role map now live in AMS_BmsConfig.h (12 NTC by role, not 8 per IC). */

/** @brief Sentinel Algorithms/AMS_bms_calc.c writes into the NTC fields of
 *         AMS_BMS_Data_t (i16_pack_ntc_cC[], i16_balance_ntc_cC,
 *         i16_critical_ntc_cC) for an NTC whose voltage divider read out of the physically
 *         valid range (disconnected sensor reading ~0V, or a shorted one
 *         reading ~Vref) — see f_BmsSafety_NtcVoltageToTempC()'s doc comment
 *         for the underlying float sentinel (-273.15C, absolute zero, an
 *         impossible real reading) this is the centi-C (*100) form of.
 *         Algorithms/AMS_thermal_algorithms.c's b_ThermalCalc_Fold() skips
 *         any input entry equal to this value rather than folding it into
 *         min/max/avg/delta — a missing/faulty NTC channel must not read as
 *         "the coldest cell in the pack." */
#define BMS_NTC_ERROR_SENTINEL_cC  ((int16_t)-27315)
/** Coolant NTC: open / short / out of range, and the Broker value before the
 *  first ADC data. Same value as the BMS NTCs (one sentinel for every NTC). */
#define COOLANT_TEMP_ERROR_cC      BMS_NTC_ERROR_SENTINEL_cC

/** @brief Bit assignments for AMS_BMS_Data_t.ui32_fault_flags. */
#define BMS_FAULT_CELL_VOLTAGE  (1u << 0)  /**< A cell is <= BMS_CELL_UNDERVOLTAGE_mV
                                             *   or >= BMS_CELL_OVERVOLTAGE_mV,
                                             *   confirmed over 4 consecutive
                                             *   samples — see
                                             *   Algorithms/AMS_bms_safety_algorithms.c */
#define BMS_FAULT_CELL_TEMP     (1u << 1)  /**< Testing_FK1: an NTC is above
                                             *   BMS_SAFETY_CELL_OT_cC or reads
                                             *   BMS_NTC_ERROR_SENTINEL_cC (this sample) */
#define BMS_FAULT_SAFETY_OPEN   (1u << 2)  /**< Testing_FK1: BMS_OK (PG10) is LOW
                                             *   (Algorithms/AMS_bms_safety_output.h) */

/**
 * @brief Battery Management System snapshot (pack-level safety data).
 *        Written by AMS_BMS_Task (LTC6813 over SPI2) — see that task's
 *        README. Not every field has a producer yet:
 *          - Per-cell voltages, NTC temperatures by role (10 pack +
 *            balancing area + critical point, see AMS_BmsConfig.h),
 *            cell-voltage dispersion, PEC error count, fault flags: real,
 *            written every BMS_Task cycle (100 ms).
 *          - balance: prepared only (always OFF, mask 0) until the
 *            balancing logic exists.
 *          - i32_pack_current_mA / ui16_soc_percent_x10: still placeholders.
 *            The LTC6813 measures cell voltage and GPIO/NTC temperature,
 *            not pack current — pack current is delivered over CAN (from
 *            wherever the current sensor lives on the bus), not by this
 *            task. Since 2026-11-18 AMS_CAN_Task publishes the IVT-S
 *            current in its own domain, AMS_PackCurrent_Data_t.
 *
 *            WARNING for whoever wires that CAN parser in: it must NOT
 *            write into THIS struct. AMS_BMS_Task already owns
 *            AMS_BMS_Data_t as sole writer (one-writer-per-struct, see
 *            docs/architecture/Data_Broker.md) and overwrites the whole snapshot,
 *            i32_pack_current_mA included, every ~100 ms — a second writer
 *            here reproduces the exact Vehicle_Data_t lost-update race
 *            that struct was split to fix. Give pack current its own
 *            domain/mutex written only by AMS_CAN_Task (or fold it into
 *            AMS_Powertrain_Data_t if it comes from the same CAN node as
 *            inverter RPM), then have AMS_Algorithms_Task's Current/Charge
 *            sections read from there instead of AMS_BMS_Data_t
 *            (docs/Tasks/AMS_BMS_Task/README.md).
 */
/** @brief Balancing state. PREPARED ONLY: no balancing logic exists yet,
 *         so it is always BMS_BALANCE_OFF and the mask always 0. */
typedef enum {
    BMS_BALANCE_OFF = 0,   /**< not balancing (the only value used today) */
} AMS_BmsBalanceState_t;

/** @brief Balancing status, published so the log and dashboards already
 *         carry it. Filled by the future balancing step of AMS_BMS_Task. */
typedef struct {
    uint32_t ui32_discharge_mask;   /* bit n = cell n being discharged (0..27) */
    uint8_t  ui8_state;             /* AMS_BmsBalanceState_t */
    uint16_t ui16_target_mV;        /* level cells are balanced down to */
} AMS_BalanceStatus_t;

typedef struct {
    uint32_t ui32_pack_voltage_mV;    /* sum of all cells, real */
    int32_t  i32_pack_current_mA;     /* signed: negative = discharging. STILL A PLACEHOLDER (IVT-S, user decision: keep for now). */
    uint16_t ui16_soc_percent_x10;    /* STILL A PLACEHOLDER — needs real pack current first */
    uint32_t ui32_fault_flags;        /* see BMS_FAULT_* above */
    uint16_t ui16_pec_errors;         /* failed LTC6813 reads since boot (saturating), counted by AMS_BMS_Task */

    AMS_CellVoltageStats_t cell_stats;   /* min/max (+ cell id) and mean of ui16_cell_mV[] (AMS_cell_stats.c) */
    AMS_BalanceStatus_t    balance;      /* prepared only: always OFF / mask 0 */

    uint16_t ui16_cell_mV[BMS_TOTAL_CELLS];          /* per series group, index = physical position */
    int16_t  i16_pack_ntc_cC[BMS_NTC_PACK_COUNT];    /* the pack NTCs (5 on the 2025 board), table order (AMS_bms_config.c); feed the thermal stats */
    int16_t  i16_balance_ntc_cC;                     /* NTC on the balancing area (not on the 2025 board: always BMS_NTC_ERROR_SENTINEL_cC) */
    int16_t  i16_critical_ntc_cC;                    /* NTC on the critical point (not on the 2025 board: always BMS_NTC_ERROR_SENTINEL_cC) */
} AMS_BMS_Data_t;

/**
 * @brief Coolant pump control mode (Algorithms/AMS_pump_calc.h).
 *        DEVELOPMENT / BENCH phase: the pump is stepped by buttons; the final
 *        control law (coolant temperature, Backlog I9) adds its own mode.
 */
typedef enum {
    PUMP_MODE_STARTUP     = 0,  /**< power-on, no command yet: pump stopped (0 %) */
    PUMP_MODE_MANUAL_STEP = 1   /**< duty set by button steps (25 % each)         */
} AMS_Pump_Mode_t;

/**
 * @brief Coolant pump command, published every control cycle (~10 ms).
 *        Single writer: Middleware/AMS_Pump_Control.c.
 */
typedef struct {
    uint16_t        ui16_pump_duty_permille;  /* duty the pump sees: 0 = stopped, 1000 = max flow */
    AMS_Pump_Mode_t e_mode;                   /* PUMP_MODE_*                                     */
    bool            b_output_ok;              /* last TIM3 compare write succeeded               */
} AMS_Pump_Data_t;

/**
 * @brief Freshness/validity of each Broker data domain.
 *
 *        "Flag only" model: the Broker marks a domain stale when it hasn't
 *        been updated within its allowed max-age window — it does NOT take
 *        any corrective action itself (no forced shutdown, no overriding
 *        other tasks). Each consuming task decides what a stale/invalid
 *        flag means for it (log a warning, hold last value, refuse to act
 *        on it, etc). See b_Broker_Get_SafetyFlags().
 */
typedef struct {
    bool b_vehicle_data_fresh;
    bool b_adc_data_fresh;
    bool b_gps_data_fresh;
    bool b_bms_data_fresh;
    bool b_telemetry_data_fresh;
    bool b_powertrain_data_fresh;
    bool b_battery_stats_fresh;
    bool b_pump_data_fresh;
    bool b_pack_current_fresh;
} AMS_Safety_Flags_t;

/**
 * @brief Full snapshot of every Broker data domain, in one struct.
 *
 *        Convenience aggregate ONLY — the Broker still stores and locks
 *        each domain independently (own mutex, own memcpy, per struct).
 *        This type exists so:
 *          1. A consumer (e.g. the dashboard printer) can fetch "everything"
 *             in one call — see b_Broker_Get_AllData() — instead of one call
 *             per struct.
 *          2. There is one place in the codebase that names every domain
 *             that exists, useful for onboarding new developers.
 *        It does NOT introduce a single global mutex — concurrency is
 *        unchanged from the per-domain locking already in the Broker.
 */
typedef struct {
    Vehicle_Data_t          vehicle;
    AMS_BMS_Data_t          bms;
    AMS_ADC_Data_t          sensors;
    GPS_Data_t              gps;
    AMS_Telemetry_Data_t    telemetry;
    AMS_Powertrain_Data_t   powertrain;
    AMS_BatteryStats_Data_t battery_stats;
    AMS_Pump_Data_t         pump;
    AMS_PackCurrent_Data_t  pack_current;
    AMS_Safety_Flags_t      safety;
} AMS_Data_t;

/**
 * @brief Flash record skeleton. Flash persistence is parked (2026-10-08):
 *        no code reads or writes it yet. Only the frame is fixed — magic
 *        first, CRC last; the payload goes between them once its fields
 *        are decided. Keep the total size a multiple of 4 (STM32 Flash HAL).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;  /* AMS_FLASH_RECORD_MAGIC when the record is valid */
    uint32_t crc;    /* CRC32 of the payload (none yet)                  */
} AMS_Flash_Record_t;

/* =========== STATE AND MODE ENUMS =========== */

/**
 * @brief Which LED to control.
 */
typedef enum {
    LED_COLOR_GREEN  = 0,
    LED_COLOR_RED    = 1,
    LED_COLOR_BLUE   = 2,
    LED_COLOR_ORANGE = 3,
    LED_COLOR_COUNT  = 4
} AMS_LED_Color_t;

/**
 * @brief What the LED should do.
 *  OFF    - LED off.
 *  ON     - LED permanently on.
 *  TOGGLE - LED toggles continuously every 500 ms.
 *  BLINK  - LED lights for LED_BLINK_DURATION_*_ms then turns off.
 */
typedef enum {
    LED_PIN_OFF    = 0,
    LED_PIN_ON     = 1,
    LED_PIN_TOGGLE = 2,
    LED_PIN_BLINK  = 3,
} AMS_LED_PinMode_t;

#endif /* AMS_DATASTRUCTS_H_ */
