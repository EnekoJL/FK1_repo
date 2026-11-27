/**
 * @file    DashboardData.hpp
 * @brief   The only data interface between the firmware and the dashboard GUI.
 *
 *          Plain C-compatible POD struct. Field names, types and units are the
 *          same as in the Data Broker (Core/Inc/AMS_DataStructs.h, copied from
 *          AMS_GitHub), so the adapter (gui/model/DashboardAdapter.cpp) is a
 *          1:1 field copy. Naming follows the AMS rules: type prefix (i32_,
 *          ui16_, b_ ...) and unit suffix (_mV, _mA, _cC, _rpm, _As, _udeg,
 *          _kmh_x1000, _percent_x10 ...).
 *
 *          All values stay in fixed-point integers. They are turned into text
 *          only when they are shown (gui/common/DashboardFormat.hpp).
 *
 *          Testing_FK1: 2025 BMS board (5 pack NTCs), no coolant / pump /
 *          suspension sensors. Field origin per sub-struct; full table in
 *          TouchGFX/docs/README.md.
 */
#ifndef DASHBOARDDATA_HPP
#define DASHBOARDDATA_HPP

#include <stdint.h>
#include <stdbool.h>

/** Must match BMS_TOTAL_CELLS and BMS_NTC_PACK_COUNT in AMS_BmsConfig.h. */
#define DASHBOARD_CELL_COUNT      28u
#define DASHBOARD_PACK_NTC_COUNT  5u

/** Sentinel for an open / shorted NTC (BMS_NTC_ERROR_SENTINEL_cC). Shown as "---". */
#define DASHBOARD_TEMP_ERROR_cC   ((int16_t)-27315)

/** Bits of ui32_fault_flags (BMS_FAULT_* in AMS_DataStructs.h). */
#define DASHBOARD_BMS_FAULT_CELL_VOLTAGE  (1u << 0)
#define DASHBOARD_BMS_FAULT_CELL_TEMP     (1u << 1)
#define DASHBOARD_BMS_FAULT_SAFETY_OPEN   (1u << 2)

/** From AMS_Powertrain_Data_t (Sevcon Gen4 inverter, CAN2 TPDO1..4). */
typedef struct {
    int32_t  i32_inverter_rpm;                /* motor speed, rpm (signed)                  */
    int32_t  i32_vehicle_speed_kmh_x1000;     /* vehicle speed, km/h x1000                  */
    int16_t  i16_throttle_percent_x10;        /* -1000..+1000 tenths of %, negative = regen */
    int32_t  i32_torque_demand_mNm;           /* torque demand, mNm                         */
    int32_t  i32_actual_torque_mNm;           /* actual motor torque, mNm                   */
    int32_t  i32_motor_current_rms_mA;        /* motor RMS current, mA                      */
    int32_t  i32_motor_temp_cC;               /* motor temperature, centi-degC              */
    uint32_t ui32_battery_voltage_mV;         /* DC bus voltage as the inverter sees it, mV */
    int32_t  i32_inverter_battery_current_mA; /* battery current as the inverter sees it    */
    int32_t  i32_target_id_mA;                /* d-axis current target / measured, mA       */
    int32_t  i32_id_mA;
    int32_t  i32_target_iq_mA;                /* q-axis current target / measured, mA       */
    int32_t  i32_iq_mA;
    int32_t  i32_ud_mV;                       /* d / q axis voltage, mV                     */
    int32_t  i32_uq_mV;
} DashboardPowertrain_t;

/** From AMS_PackCurrent_Data_t (Isabellenhuette IVT-S, CAN2). */
typedef struct {
    int32_t  i32_pack_current_mA;  /* pack current of record, mA, sign as the sensor sends it */
    int32_t  i32_charge_As;        /* charge counter of the sensor, ampere-seconds            */
    int16_t  i16_sensor_temp_cC;   /* shunt temperature inside the sensor, centi-degC          */
    uint32_t ui32_frames_lost;     /* gaps in the current message counter since boot          */
    bool     b_result_invalid;     /* sensor says: do not trust this value                     */
} DashboardPackCurrent_t;

/** From AMS_CellVoltageStats_t (AMS_BMS_Data_t.cell_stats). Ids are 0-based. */
typedef struct {
    uint16_t ui16_min_mV;
    uint16_t ui16_max_mV;
    uint16_t ui16_mean_mV;
    uint8_t  ui8_min_cell_id;
    uint8_t  ui8_max_cell_id;
} DashboardCellStats_t;

/** From AMS_BMS_Data_t (2 x LTC6813 over isoSPI, 2025 BMS board). */
typedef struct {
    uint32_t ui32_pack_voltage_mV;    /* sum of all cells (upstream of the contactors, D.7.2.5) */
    uint16_t ui16_soc_percent_x10;    /* PLACEHOLDER in the firmware: shown as "--"             */
    uint32_t ui32_fault_flags;        /* DASHBOARD_BMS_FAULT_* bits                             */
    uint16_t ui16_pec_errors;         /* failed LTC6813 reads since boot                        */
    DashboardCellStats_t cell_stats;
    uint16_t ui16_cell_mV[DASHBOARD_CELL_COUNT];          /* index = physical position      */
    int16_t  i16_pack_ntc_cC[DASHBOARD_PACK_NTC_COUNT];   /* the 5 pack NTCs, table order   */
} DashboardBms_t;

/** From AMS_ThermalStats_t (AMS_BatteryStats_Data_t.thermal, over the pack NTCs). */
typedef struct {
    int16_t i16_max_cell_temp_cC;
    int16_t i16_min_cell_temp_cC;
    int16_t i16_avg_cell_temp_cC;
    uint8_t ui8_hottest_cell_id;      /* 0-based index into i16_pack_ntc_cC[] */
} DashboardThermal_t;

/** From AMS_ADC_Data_t (MCU) and Vehicle_Data_t (12 V on PB1). */
typedef struct {
    int32_t  i32_mcu_temp_cC;
    uint32_t ui32_battery_12v_mV;
} DashboardSensors_t;

/** From GPS_Data_t (NEO-M9N, RMC). */
typedef struct {
    bool     b_fix_valid;
    int32_t  i32_vel_kmh_x1000;
    int32_t  i32_latitude_udeg;        /* micro-degrees, negative = S */
    int32_t  i32_longitude_udeg;       /* micro-degrees, negative = W */
    uint8_t  ui8_hour;                 /* UTC */
    uint8_t  ui8_minute;
    uint8_t  ui8_second;
    uint8_t  ui8_day;
    uint8_t  ui8_month;
    uint16_t ui16_year;
    uint32_t ui32_lost_fix_count;      /* valid -> invalid transitions since boot */
} DashboardGps_t;

/** Firmware state with no Broker domain (always current, never stale):
 *  b_BMS_IsSafetyOutputOk(), AMS_UiEvents, AMS_Logger_Task getters. */
typedef struct {
    bool     b_bms_safety_ok;          /* BMS_OK (PG10) HIGH                            */
    bool     b_record_armed;           /* rider asked for an SD recording (long press)  */
    bool     b_recording;              /* the logger is writing a file                  */
    uint8_t  ui8_sd_write_errors;      /* failed f_write / f_sync since boot            */
    uint32_t ui32_sd_dropped_records;  /* records lost with the RAM pool full           */
    bool     b_sim_data;               /* invented data: FEATURE_SIM_DATA_ENABLE on the
                                          board, always in the PC simulator (SIM chip)  */
} DashboardSystem_t;

/** From AMS_Safety_Flags_t. A domain that is not fresh is shown as "---". */
typedef struct {
    bool b_powertrain_data_fresh;
    bool b_bms_data_fresh;            /* also covers thermal (computed from the BMS NTCs) */
    bool b_adc_data_fresh;            /* MCU temperature                                  */
    bool b_vehicle_data_fresh;        /* 12 V                                             */
    bool b_gps_data_fresh;
    bool b_pack_current_fresh;
} DashboardFreshness_t;

/** Everything the dashboard shows. */
typedef struct {
    DashboardPowertrain_t  powertrain;
    DashboardPackCurrent_t pack_current;
    DashboardBms_t         bms;
    DashboardThermal_t     thermal;
    DashboardSensors_t     sensors;
    DashboardGps_t         gps;
    DashboardSystem_t      system;
    DashboardFreshness_t   fresh;
} DashboardData_t;

#endif // DASHBOARDDATA_HPP
