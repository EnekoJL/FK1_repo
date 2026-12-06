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
 *          suspension sensors, no IVT-S (battery current and power come from
 *          the Sevcon). `peaks` is the only part computed by the GUI itself
 *          (PeakTracker), not copied from the firmware. Field origin per sub-struct; full table in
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
    int32_t  i32_heatsink_temp_cC;            /* inverter heatsink temperature, centi-degC  */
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

/** From GPS_Data_t (NEO-M9N, RMC): header chip / clock and RIDE speed only. */
typedef struct {
    bool     b_fix_valid;
    int32_t  i32_vel_kmh_x1000;
    uint8_t  ui8_hour;                 /* UTC */
    uint8_t  ui8_minute;
    uint8_t  ui8_second;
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

/** Log files on the SD card, newest first (AMS_Logger_Task vd_Logger_GetFileList,
 *  mirror of LogFileList_t in Algorithms/AMS_log_file_list.h). Start date /
 *  time = UTC from the file name; the FILES page shows it in local time. */
#define DASHBOARD_FILE_ROWS 8
enum
{
    DASHBOARD_FILE_DURATION_NONE = 0,       /* unknown: "---"                    */
    DASHBOARD_FILE_DURATION_ESTIMATED = 1,  /* from the size: "~"                */
    DASHBOARD_FILE_DURATION_EXACT = 2
};
typedef struct {
    bool     b_has_time;               /* false = session_NNN.bin (no GPS date)  */
    bool     b_recording;              /* the logger is writing it now           */
    uint8_t  e_duration;               /* DASHBOARD_FILE_DURATION_*              */
    uint8_t  ui8_month;
    uint8_t  ui8_day;
    uint8_t  ui8_hour;
    uint8_t  ui8_minute;
    uint8_t  ui8_second;
    uint16_t ui16_year;
    uint16_t ui16_index;               /* _N suffix or session number            */
    uint32_t ui32_size_B;
    uint32_t ui32_duration_s;
} DashboardFile_t;

typedef struct {
    DashboardFile_t entries[DASHBOARD_FILE_ROWS];
    uint8_t  ui8_count;
    uint16_t ui16_total_files;         /* log files on the card, also those not listed */
} DashboardFiles_t;

/** From AMS_Safety_Flags_t. A domain that is not fresh is shown as "---". */
typedef struct {
    bool b_powertrain_data_fresh;
    bool b_bms_data_fresh;            /* also covers thermal (computed from the BMS NTCs) */
    bool b_adc_data_fresh;            /* MCU temperature                                  */
    bool b_vehicle_data_fresh;        /* 12 V                                             */
    bool b_gps_data_fresh;
} DashboardFreshness_t;

/** One extreme value seen since power-on. b_valid = false until the first
 *  fresh reading: shown as "---". ui8_id = cell / NTC index (0-based) where
 *  it applies. */
typedef struct {
    bool    b_valid;
    int32_t i32_value;
    uint8_t ui8_id;
} DashboardPeak_t;

/** Extremes since power-on (PeakTracker, GUI side, from the 20 Hz snapshots:
 *  a spike shorter than 50 ms may be missed). For the quick look in the box.
 *  Battery current / power: discharge > 0 (Sevcon sign, to confirm on the
 *  bike); regen current keeps the most negative value. */
typedef struct {
    DashboardPeak_t pack_voltage_max_mV;
    DashboardPeak_t pack_voltage_min_mV;
    DashboardPeak_t cell_max_mV;            /* with the cell id */
    DashboardPeak_t cell_min_mV;            /* with the cell id */
    DashboardPeak_t pack_temp_max_cC;       /* with the NTC id  */
    DashboardPeak_t motor_temp_max_cC;
    DashboardPeak_t heatsink_temp_max_cC;
    DashboardPeak_t cell_delta_max_mV;      /* max - min cell at the same moment */
    DashboardPeak_t speed_max_kmh_x1000;    /* GPS, with fix */
    DashboardPeak_t rpm_max;
    DashboardPeak_t torque_max_mNm;
    DashboardPeak_t power_max_W;
    DashboardPeak_t battery_current_max_mA;
    DashboardPeak_t regen_current_max_mA;   /* most negative battery current */
    DashboardPeak_t id_peak_mA;             /* largest |Id|, sign kept */
    DashboardPeak_t iq_peak_mA;             /* largest |Iq|, sign kept */
    DashboardPeak_t battery_12v_min_mV;
} DashboardPeaks_t;

/** Everything the dashboard shows. */
typedef struct {
    DashboardPowertrain_t  powertrain;
    DashboardBms_t         bms;
    DashboardThermal_t     thermal;
    DashboardSensors_t     sensors;
    DashboardGps_t         gps;
    DashboardSystem_t      system;
    DashboardFreshness_t   fresh;
    DashboardPeaks_t       peaks;
    DashboardFiles_t       files;
} DashboardData_t;

#endif // DASHBOARDDATA_HPP
