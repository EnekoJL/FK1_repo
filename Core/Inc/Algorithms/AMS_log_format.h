/**
 * @file    AMS_log_format.h
 * @brief   On-disk wire format of the SD-card event log (binary, little-endian).
 *
 *          Pure type definitions — zero Broker/RTOS/hardware dependency. This
 *          header is the single source of truth for the file layout: the PC
 *          decoder in tools/ must mirror it. Any change to a struct below must
 *          bump LOG_FORMAT_VERSION.
 *
 *          File layout:
 *            - The file is a sequence of LOG_BLOCK_SIZE_B blocks (whole SD
 *              sectors, so every f_write is a sector-aligned DMA transfer).
 *            - Each block holds back-to-back records: LogRecordHeader_t
 *              followed by ui8_payload_len payload bytes.
 *            - The unused tail of a block is zero. Parser rule: if the next
 *              header's source_id is LOG_SRC_PAD, or fewer than
 *              sizeof(LogRecordHeader_t) bytes remain in the block, jump to
 *              the next block boundary.
 *            - The first record of every file is LOG_SRC_FILE_HEADER.
 *
 *          See docs/Tasks/AMS_Logger_Task/README.md for the design rationale.
 */
#ifndef ALGORITHMS_LOG_FORMAT_H_
#define ALGORITHMS_LOG_FORMAT_H_

#include <stdint.h>
#include "AMS_DataStructs.h"   /* BMS_TOTAL_CELLS, BMS_NTC_PACK_COUNT (AMS_BmsConfig.h) */

#define LOG_FORMAT_VERSION  3U   /* v3 (2026-11): ADC record v3 + LiveLink records; v2: BMS 28S */
#define LOG_BLOCK_SIZE_B    4096U  /**< Whole SD sectors -> FatFs direct multi-sector DMA write */
#define LOG_MAX_PAYLOAD_B   200U   /**< Hard cap per record, keeps the producer critical section bounded */

_Static_assert((LOG_BLOCK_SIZE_B % 512U) == 0U, "Block must be a whole number of SD sectors");
_Static_assert(LOG_BLOCK_SIZE_B <= UINT16_MAX, "Block fill counter is 16-bit");
_Static_assert(LOG_MAX_PAYLOAD_B <= UINT8_MAX, "Payload length is 8-bit on the wire");

/**
 * @brief Record type, stored as uint8_t in LogRecordHeader_t.ui8_source_id.
 *        0x00 is reserved: a zero byte there means "padding, skip to next block".
 */
typedef enum {
    LOG_SRC_PAD          = 0x00U,
    LOG_SRC_FILE_HEADER  = 0x01U,
    LOG_SRC_CAN_INVERTER = 0x10U,
    LOG_SRC_SENSORS_ADC  = 0x20U,
    LOG_SRC_SUSPENSION   = 0x21U,   /**< both suspension travels only, LiveLink 100 Hz */
    LOG_SRC_GPS_RMC      = 0x30U,
    LOG_SRC_GPS_STATUS   = 0x31U,
    LOG_SRC_BMS_SPI      = 0x40U,
    LOG_SRC_BMS_STATUS   = 0x41U,
    LOG_SRC_PUMP         = 0x50U,
    LOG_SRC_CONSOLE      = 0xE0U,   /**< printf text, payload = raw chars (LiveLink only) */
    LOG_SRC_LOGGER_STATS = 0xF0U,
    LOG_SRC_SYSTEM_HEALTH = 0xF1U,
} LogSourceId_t;

/**
 * @brief Header in front of every record. 8 bytes on the wire.
 */
typedef struct __attribute__((packed)) {
    uint32_t ui32_timestamp_ms; /**< RTOS tick (1 kHz) when the record entered the buffer */
    uint16_t ui16_seq;          /**< Global counter, also consumed by dropped records -> a gap = data loss */
    uint8_t  ui8_source_id;     /**< LogSourceId_t */
    uint8_t  ui8_payload_len;   /**< Payload bytes following this header */
} LogRecordHeader_t;
_Static_assert(sizeof(LogRecordHeader_t) == 8U, "Wire format: header must be 8 bytes");

/* =========================================================================
 * Payloads, one per LogSourceId_t
 * ========================================================================= */

/** LOG_SRC_FILE_HEADER — first record of every file, and the LiveLink hello.
 *  8 bytes. The firmware version fields were appended on 2026-11-13 (format v3
 *  had no released SD decoder yet, so no version bump). */
typedef struct __attribute__((packed)) {
    uint8_t  ui8_format_version;  /**< LOG_FORMAT_VERSION */
    uint8_t  ui8_num_blocks;      /**< RAM blocks in the pool (diagnostic only; 0 on LiveLink) */
    uint16_t ui16_block_size_B;   /**< LOG_BLOCK_SIZE_B — the decoder's block stride */
    uint8_t  ui8_fw_major;        /**< FW_VERSION_MAJOR (AMS_Version.h) */
    uint8_t  ui8_fw_minor;        /**< FW_VERSION_MINOR */
    uint8_t  ui8_fw_patch;        /**< FW_VERSION_PATCH */
    uint8_t  ui8_build_flags;     /**< FW_BUILD_FLAG_* (bit 0 = Debug build) */
} LogPayloadFileHeader_t;

/** LOG_SRC_CAN_INVERTER — one raw CAN frame, decoded offline. */
typedef struct __attribute__((packed)) {
    uint16_t ui16_can_id;         /**< 11-bit standard ID */
    uint8_t  ui8_dlc;
    uint8_t  aui8_data[8];
} LogPayloadCan_t;

/** LOG_SRC_SENSORS_ADC (format v3) — one ADC snapshot: the VDD-compensated
 *  pin voltages (raw physical input), the values the firmware derives from
 *  them (12 V battery, suspension travel, °C), so the PC needs no sensor
 *  formula. u32 Broker fields are saturated to u16, i32 to i16. 22 bytes. */
typedef struct __attribute__((packed)) {
    uint16_t ui16_batt_12v_pin_mV;    /**< 12 V sense at the ADC pin (ui32_voltage_adc1_mV) */
    uint16_t ui16_susp_1_pin_mV;      /**< suspension 1 at the pin (ui32_voltage_adc2_ch1_mV) */
    uint16_t ui16_susp_2_pin_mV;      /**< suspension 2 at the pin (ui32_voltage_adc2_ch2_mV) */
    uint16_t ui16_pump_pot_mV;        /**< pump pot at the pin (parked: no connector yet) */
    uint16_t ui16_vdda_mV;            /**< real VDDA from VREFINT */
    int16_t  i16_mcu_temp_cC;         /**< MCU junction temperature */
    int16_t  i16_coolant_inlet_cC;    /**< COOLANT_TEMP_ERROR_cC when invalid */
    int16_t  i16_coolant_outlet_cC;   /**< COOLANT_TEMP_ERROR_cC when invalid */
    uint16_t ui16_battery_12v_mV;     /**< 12 V battery after the divider (Vehicle_Data_t) */
    uint16_t ui16_susp_travel_1_dmm;  /**< front travel, tenths of mm (Vehicle_Data_t) */
    uint16_t ui16_susp_travel_2_dmm;  /**< rear travel, tenths of mm (Vehicle_Data_t) */
} LogPayloadAdc_t;

/** LOG_SRC_GPS_RMC — one parsed RMC sentence. Units mirror GPS_Data_t. */
typedef struct __attribute__((packed)) {
    int32_t  i32_latitude_udeg;
    int32_t  i32_longitude_udeg;
    int32_t  i32_vel_kmh_x1000;
    uint32_t ui32_utc_time_of_day_ms; /**< hour/minute/second/millisecond folded into ms since 00:00 UTC */
    uint16_t ui16_course_cdeg;        /**< 0.01 deg, 0..35999 */
    uint16_t ui16_year;
    uint8_t  ui8_month;
    uint8_t  ui8_day;
    uint8_t  ui8_fix_valid;           /**< 1 = RMC status 'A' */
} LogPayloadGps_t;

/** LOG_SRC_SUSPENSION — the two suspension travels alone, small enough to send
 *  at 100 Hz (Vehicle_Data_t, saturated to u16). 4 bytes. */
typedef struct __attribute__((packed)) {
    uint16_t ui16_susp_travel_1_dmm;  /**< front fork, tenths of mm (0…1500) */
    uint16_t ui16_susp_travel_2_dmm;  /**< rear, tenths of mm (0…500) */
} LogPayloadSuspension_t;

/** LOG_SRC_GPS_STATUS — GPS reception diagnostics, copied from GPS_Data_t.
 *  Fix age = record timestamp − ui32_last_fix_tick_ms (0 = never had a fix). */
typedef struct __attribute__((packed)) {
    uint32_t ui32_lost_fix_count;      /**< valid -> invalid transitions since boot */
    uint32_t ui32_current_no_fix_ms;   /**< current outage, 0 while the fix is valid */
    uint32_t ui32_no_fix_duration_ms;  /**< cumulative time without fix */
    uint32_t ui32_last_fix_tick_ms;    /**< RTOS tick of the last valid RMC */
} LogPayloadGpsStatus_t;

/** LOG_SRC_BMS_SPI (format v2) — one BMS measurement cycle: the 28 cell
 *  voltages and the 12 NTC temperatures, raw, nothing else. Every derived
 *  figure (pack voltage, min/max, mean, dispersion, trends) is computed on
 *  the PC from these values, not on the MCU. Units mirror AMS_BMS_Data_t.
 *  80 bytes (+ 8 header) at 10 Hz = ~880 B/s. */
/** Pack-NTC slots in the BMS record. Kept at the AMS_GitHub value (10) so the
 *  AMS log decoder reads Testing_FK1 files unchanged: the first
 *  BMS_NTC_PACK_COUNT slots are real, the rest hold BMS_NTC_ERROR_SENTINEL_cC. */
#define LOG_BMS_PACK_NTC_SLOTS  10u
_Static_assert(BMS_NTC_PACK_COUNT <= LOG_BMS_PACK_NTC_SLOTS, "more pack NTCs than log slots");

typedef struct __attribute__((packed)) {
    uint16_t aui16_cell_mV[BMS_TOTAL_CELLS];          /**< 28 series groups */
    int16_t  ai16_pack_ntc_cC[LOG_BMS_PACK_NTC_SLOTS]; /**< pack NTCs, role-map order (Testing_FK1: 5 real + 5 sentinel) */
    int16_t  i16_balance_ntc_cC;                      /**< balancing area */
    int16_t  i16_critical_ntc_cC;                     /**< critical point */
} LogPayloadBms_t;

/** LOG_SRC_BMS_STATUS — BMS fault word and SPI read errors, from AMS_BMS_Data_t. */
typedef struct __attribute__((packed)) {
    uint32_t ui32_fault_flags;   /**< BMS_FAULT_* bits */
    uint16_t ui16_pec_errors;    /**< failed LTC6813 reads since boot (saturating) */
} LogPayloadBmsStatus_t;

/** LOG_SRC_PUMP — coolant pump command, from AMS_Pump_Data_t. */
typedef struct __attribute__((packed)) {
    uint16_t ui16_pump_duty_permille;  /**< 0 = stopped, 1000 = max flow */
    uint8_t  ui8_mode;                 /**< AMS_Pump_Mode_t */
    uint8_t  ui8_output_ok;            /**< 1 = last TIM3 compare write succeeded */
} LogPayloadPump_t;

/** Bits of LogPayloadHealth_t.ui8_fresh_mask (1 = Broker domain fresh). */
#define LOG_FRESH_BIT_VEHICLE        0x01U
#define LOG_FRESH_BIT_ADC            0x02U
#define LOG_FRESH_BIT_GPS            0x04U
#define LOG_FRESH_BIT_BMS            0x08U
#define LOG_FRESH_BIT_TELEMETRY      0x10U
#define LOG_FRESH_BIT_POWERTRAIN     0x20U
#define LOG_FRESH_BIT_BATTERY_STATS  0x40U
#define LOG_FRESH_BIT_PUMP           0x80U

/** LogPayloadHealth_t.ui8_status_flags: no bits defined, always 0 (the
 *  health record is LiveLink only, not written to the SD). Testing_FK1 marks
 *  simulated data in the file header instead: FW_BUILD_FLAG_SIM_DATA. */

/** LOG_SRC_SYSTEM_HEALTH — firmware health for the live view. Uptime = record timestamp. */
typedef struct __attribute__((packed)) {
    uint32_t ui32_broker_faults;        /**< Broker mutex timeouts since boot */
    uint32_t ui32_console_dropped_B;    /**< printf bytes lost because the console queue was full */
    uint16_t ui16_link_dropped_frames;  /**< LiveLink frames not sent (UART busy / build error), saturating */
    uint8_t  ui8_fresh_mask;            /**< LOG_FRESH_BIT_* */
    uint8_t  ui8_status_flags;          /**< LOG_STATUS_BIT_* */
} LogPayloadHealth_t;

/** LOG_SRC_LOGGER_STATS — the logger measuring itself, emitted after each f_sync. */
typedef struct __attribute__((packed)) {
    uint32_t ui32_dropped_records;  /**< Cumulative since boot */
    uint16_t ui16_max_write_ms;     /**< Worst f_write of one block since boot */
    uint16_t ui16_max_sync_ms;      /**< Worst f_sync since boot */
    uint16_t ui16_broker_faults;    /**< Cumulative Data Broker mutex timeouts (saturating) */
    uint8_t  ui8_full_count_max;    /**< Most blocks ever waiting for SD (N-1 = at the edge of dropping) */
    uint8_t  ui8_write_errors;      /**< Saturating count of failed f_write/f_sync */
} LogPayloadStats_t;

_Static_assert(sizeof(LogPayloadFileHeader_t) <= LOG_MAX_PAYLOAD_B, "payload too big");
_Static_assert(sizeof(LogPayloadCan_t)        <= LOG_MAX_PAYLOAD_B, "payload too big");
_Static_assert(sizeof(LogPayloadAdc_t)        <= LOG_MAX_PAYLOAD_B, "payload too big");
_Static_assert(sizeof(LogPayloadGps_t)        <= LOG_MAX_PAYLOAD_B, "payload too big");
_Static_assert(sizeof(LogPayloadBms_t)        <= LOG_MAX_PAYLOAD_B, "payload too big");
_Static_assert(sizeof(LogPayloadBms_t)        == 80u, "BMS record v2 layout changed: bump LOG_FORMAT_VERSION and update the decoder");
_Static_assert(sizeof(LogPayloadStats_t)      <= LOG_MAX_PAYLOAD_B, "payload too big");
/* Pinned sizes: a layout change fails the build until LOG_FORMAT_VERSION and the PC decoders follow. */
_Static_assert(sizeof(LogPayloadAdc_t)        == 22u, "ADC record v3 layout changed");
_Static_assert(sizeof(LogPayloadGpsStatus_t)  == 16u, "GPS status record layout changed");
_Static_assert(sizeof(LogPayloadFileHeader_t) == 8u,  "File header record layout changed");
_Static_assert(sizeof(LogPayloadSuspension_t) == 4u,  "Suspension record layout changed");
_Static_assert(sizeof(LogPayloadBmsStatus_t)  == 6u,  "BMS status record layout changed");
_Static_assert(sizeof(LogPayloadPump_t)       == 4u,  "Pump record layout changed");
_Static_assert(sizeof(LogPayloadHealth_t)     == 12u, "Health record layout changed");
_Static_assert(sizeof(LogPayloadGps_t)        == 23u, "GPS record layout changed");
_Static_assert(sizeof(LogPayloadStats_t)      == 12u, "Logger stats record layout changed");
_Static_assert(sizeof(LogPayloadCan_t)        == 11u, "CAN record layout changed");

#endif /* ALGORITHMS_LOG_FORMAT_H_ */
