/**
 * @file    AMS_CanConfig.h
 * @brief   CAN2 bus map: node IDs, frame sizes, hardware filter banks and the
 *          RX queue depth. Single source of truth — see
 *          docs/architecture/CAN_Protocol.md. One section per node.
 *
 *          Only standard (11-bit) DATA frames reach the firmware: the filters
 *          also compare the IDE and RTR bits (Drivers_Custom/AMS_can_driver.c).
 */

#ifndef AMS_CAN_CONFIG_H_
#define AMS_CAN_CONFIG_H_

#include <stdint.h>

/* =========================================================================
 * Node 1: Sevcon Gen4 inverter (CANopen node ID 1, little endian)
 * ========================================================================= */
#define CAN_ID_SEVCON_TPDO1      0x181U  /**< Target Id/Iq, Id/Iq (A, 0.0625/LSB)       */
#define CAN_ID_SEVCON_TPDO2      0x281U  /**< Velocity (RPM), torque demand/actual (Nm) */
#define CAN_ID_SEVCON_TPDO3      0x381U  /**< Battery V, motor I RMS, batt I, motor T   */
#define CAN_ID_SEVCON_TPDO4      0x481U  /**< Ud, Uq, throttle, heatsink temperature    */
/* Payload length of each TPDO = its PDO mapping (1A00h..1A03h). A frame of
 * any other length is a different mapping: rejected as BAD_DLC, never
 * decoded with the wrong layout. TPDO4 has 7 bytes on our Gen4 (bench
 * 2026-12-03): the heatsink temperature is a single byte. */
#define CAN_SEVCON_TPDO1_DLC     8U
#define CAN_SEVCON_TPDO2_DLC     8U
#define CAN_SEVCON_TPDO3_DLC     8U
#define CAN_SEVCON_TPDO4_DLC     7U

/* Bits of AMS_Powertrain_Data_t.ui8_tpdo_seen_mask: a field is a real reading
 * only once the TPDO that carries it has arrived at least once. */
#define CAN_SEVCON_SEEN_TPDO1    0x01U
#define CAN_SEVCON_SEEN_TPDO2    0x02U
#define CAN_SEVCON_SEEN_TPDO3    0x04U
#define CAN_SEVCON_SEEN_TPDO4    0x08U

/* =========================================================================
 * Node 2: Isabellenhütte IVT-S-1K-U0-I-CAN1-12/24 current sensor
 * Datasheet 1.03 ch. 8 (docs/datasheets/current_sensor/). BIG endian.
 * Configured once on the bench with tools/Isabellenhute_Emulator
 * (isascale-configure apply-ams): I every 20 ms (factory), T every 1 s,
 * As every 100 ms, error bits 2/3 reported. The firmware never sends commands.
 * ========================================================================= */
#define CAN_ID_IVT_RESULT_I      0x521U  /**< IVT_Msg_Result_I: pack current, mA */
#define CAN_ID_IVT_RESULT_T      0x525U  /**< IVT_Msg_Result_T: sensor (shunt) temperature, 0.1 degC */
#define CAN_ID_IVT_RESULT_AS     0x527U  /**< IVT_Msg_Result_As: charge counter, As */
#define CAN_IVT_RESULT_DLC       6U      /**< Result frames carry 6 bytes */
#define CAN_IVT_RESULT_PERIOD_MS 20U     /**< Cycle time of the current result */
#define CAN_IVT_TEMP_PERIOD_MS   1000U   /**< Cycle time of the temperature result */
#define CAN_IVT_CHARGE_PERIOD_MS 100U    /**< Cycle time of the charge counter result */

/* Result frame: DB0 = mux (channel), DB1 low nibble = message counter,
 * DB1 high nibble = state bits, DB2..DB5 = signed 32-bit value. */
#define CAN_IVT_MUX_CURRENT      0x00U   /**< mux of IVT_Msg_Result_I */
#define CAN_IVT_MUX_TEMPERATURE  0x04U   /**< mux of IVT_Msg_Result_T */
#define CAN_IVT_MUX_CHARGE       0x06U   /**< mux of IVT_Msg_Result_As */
#define CAN_IVT_MUX_MAX          0x07U   /**< 0x00 I .. 0x07 Wh; anything above is not a result */
#define CAN_IVT_COUNTER_MASK     0x0FU   /**< 4-bit cyclic counter, per channel */

/* IVT_Result_state bits (DB1 high nibble, datasheet 8.2) */
#define CAN_IVT_STATE_OVERCURRENT     0x01U  /**< OCS: over-current threshold active */
#define CAN_IVT_STATE_RESULT_INVALID  0x02U  /**< this result out of range, reduced precision or measurement error */
#define CAN_IVT_STATE_ANY_MEAS_ERROR  0x04U  /**< any result has a measurement error */
#define CAN_IVT_STATE_SYSTEM_ERROR    0x08U  /**< system error: sensor function not ensured */

/* Bits of AMS_PackCurrent_Data_t.ui8_results_seen_mask: a value is a real
 * reading only once its result frame has arrived at least once. */
#define CAN_IVT_SEEN_CURRENT     0x01U
#define CAN_IVT_SEEN_TEMPERATURE 0x02U
#define CAN_IVT_SEEN_CHARGE      0x04U

/* =========================================================================
 * CAN2 hardware filters
 * STM32F4 CAN1/CAN2 share 28 banks: 0..13 = CAN1, 14..27 = CAN2.
 * One exact-match bank (mask 0x7FF) per ID. Banks 21..27 are free.
 * ========================================================================= */
#define CAN_STD_ID_MASK          0x7FFU  /**< Exact match on all 11 standard ID bits */
#define CAN_FILTER_BANK_TPDO1    14U
#define CAN_FILTER_BANK_TPDO2    15U
#define CAN_FILTER_BANK_TPDO3    16U
#define CAN_FILTER_BANK_TPDO4    17U
#define CAN_FILTER_BANK_IVT_I    18U
#define CAN_FILTER_BANK_IVT_T    19U
#define CAN_FILTER_BANK_IVT_AS   20U

/* =========================================================================
 * RX path
 * ========================================================================= */
#define CAN_MAX_DLC              8U      /**< Classic CAN payload */
#define CAN_RX_QUEUE_CAPACITY    16U     /**< ISR -> task FreeRTOS queue depth (16 B per slot) */

/**
 * @brief Result of decoding one frame, shared by every node parser
 *        (Algorithms/AMS_sevcon_parser.h, ...). The CAN task keeps one
 *        counter per failure kind.
 */
typedef enum {
    CAN_PARSE_OK = 0,        /**< Frame decoded into the output */
    CAN_PARSE_UNKNOWN_ID,    /**< ID not handled by this parser: output untouched */
    CAN_PARSE_BAD_DLC,       /**< Payload length wrong for that frame (Sevcon: not the mapped length, IVT-S: too short): output untouched */
    CAN_PARSE_BAD_CONTENT,   /**< Right size, impossible content (e.g. unknown mux): output untouched */
    CAN_PARSE_INVALID_ARG    /**< NULL pointer: output untouched */
} CanParseResult_t;

#endif /* AMS_CAN_CONFIG_H_ */
