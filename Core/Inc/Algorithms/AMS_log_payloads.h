/**
 * @file    AMS_log_payloads.h
 * @brief   Converters from Broker/domain structs to SD event-log payloads.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency. One
 *          function per LogSourceId_t, so every producer task stays a
 *          one-liner: fill the payload here, pass it to b_Logger_WriteEvent().
 */
#ifndef ALGORITHMS_LOG_PAYLOADS_H_
#define ALGORITHMS_LOG_PAYLOADS_H_

#include "AMS_DataStructs.h"
#include "Algorithms/AMS_log_format.h"

/**
 * @brief Packs one GPS_Data_t snapshot into the LOG_SRC_GPS_RMC payload.
 *        UTC hour/minute/second/millisecond are folded into ms since 00:00.
 * @param  p_gps  Snapshot to convert. NULL returns an all-zero payload.
 */
LogPayloadGps_t LogPayload_FromGps(const GPS_Data_t *p_gps);

/**
 * @brief  BMS snapshot -> LOG_SRC_BMS_SPI record (format v2): the 28 cell
 *         voltages and the 12 NTC temperatures, copied (no computation).
 *         All zero for a NULL input.
 */
LogPayloadBms_t LogPayload_FromBms(const AMS_BMS_Data_t *p_bms);

/**
 * @brief  ADC + vehicle snapshot -> LOG_SRC_SENSORS_ADC record (format v3).
 *         u32 values above 65535 are saturated to 65535, the i32 MCU
 *         temperature to the int16 range. A NULL argument leaves its fields 0.
 */
LogPayloadAdc_t LogPayload_FromAdc(const AMS_ADC_Data_t *p_adc, const Vehicle_Data_t *p_vehicle);

/**
 * @brief  One received CAN frame -> LOG_SRC_CAN_INVERTER record (raw, decoded
 *         on the PC). The ID keeps its 11 standard bits, DLC is clamped to 8,
 *         the bytes after DLC are 0. NULL p_data gives DLC 0 and no bytes.
 */
LogPayloadCan_t LogPayload_FromCan(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc);

/** @brief Suspension travels -> LOG_SRC_SUSPENSION record (saturated to u16). All zero for NULL. */
LogPayloadSuspension_t LogPayload_FromSuspension(const Vehicle_Data_t *p_vehicle);

/** @brief GPS diagnostics -> LOG_SRC_GPS_STATUS record (copy). All zero for NULL. */
LogPayloadGpsStatus_t LogPayload_FromGpsStatus(const GPS_Data_t *p_gps);

/** @brief BMS fault word and PEC errors -> LOG_SRC_BMS_STATUS record. All zero for NULL. */
LogPayloadBmsStatus_t LogPayload_FromBmsStatus(const AMS_BMS_Data_t *p_bms);

/**
 * @brief  LOG_SRC_FILE_HEADER record: LOG_FORMAT_VERSION, block size, firmware
 *         version and build flags (AMS_Version.h). Used by the SD logger (first
 *         record of every file) and by LiveLink (hello, ui8_num_blocks = 0).
 * @param  ui8_num_blocks  RAM blocks in the logger pool (diagnostic only).
 */
LogPayloadFileHeader_t LogPayload_FileHeader(uint8_t ui8_num_blocks);

/** @brief Pump command -> LOG_SRC_PUMP record. All zero for NULL. */
LogPayloadPump_t LogPayload_FromPump(const AMS_Pump_Data_t *p_pump);

/**
 * @brief  System health -> LOG_SRC_SYSTEM_HEALTH record.
 * @param  p_flags                   Broker freshness; NULL = no domain fresh (mask 0).
 * @param  ui32_broker_faults        ui32_Broker_GetFaultCount().
 * @param  ui32_console_dropped_B    Console bytes lost so far.
 * @param  ui16_link_dropped_frames  LiveLink frames not sent so far.
 * @param  ui8_status_flags          LOG_STATUS_BIT_* (copied).
 */
LogPayloadHealth_t LogPayload_FromHealth(const AMS_Safety_Flags_t *p_flags, uint32_t ui32_broker_faults,
                                         uint32_t ui32_console_dropped_B, uint16_t ui16_link_dropped_frames,
                                         uint8_t ui8_status_flags);

/**
 * @brief Formats a log filename based on GPS date/time or fallback session index.
 *        If GPS year is valid (>= 2024, valid month and day):
 *          ui16_collision_idx == 0 -> "YYYYMMDD_HHMMSS.bin"
 *          ui16_collision_idx > 0  -> "YYYYMMDD_HHMMSS_1.bin", etc.
 *        If GPS year is invalid (< 2024 or NULL):
 *          "session_%03u.bin" (e.g. session_000.bin, session_001.bin)
 *
 * @param  p_gps               Pointer to current GPS snapshot (can be NULL).
 * @param  ui16_collision_idx  Collision index (0 for initial try, 1.. for conflicts).
 * @param  s_out_filename      Output buffer to receive the filename.
 * @param  ui8_max_len         Maximum size of s_out_filename.
 * @retval bool                true on success, false if parameters invalid or buffer too small.
 */
bool b_LogPayload_FormatFilename(const GPS_Data_t *p_gps, uint16_t ui16_collision_idx, char *s_out_filename, uint8_t ui8_max_len);

#endif /* ALGORITHMS_LOG_PAYLOADS_H_ */
