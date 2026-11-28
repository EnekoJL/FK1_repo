/**
 * @file    AMS_LogConfig.h
 * @brief   SD log: how often each record is written to the card.
 *          THE place to change logging rates. Format of every record:
 *          docs/architecture/Log_Format.md (source of truth for the layout:
 *          Algorithms/AMS_log_format.h).
 *
 *          How it works: each producer task writes its own record right
 *          after it publishes fresh data to the Broker, so every logged
 *          sample is a real new measurement (no repeated or interpolated
 *          values) with the tick of the moment it was produced. A rate below
 *          the producer rate keeps every N-th sample (N = producer rate /
 *          log rate, AMS_log_decimator.c), so it must divide the producer
 *          rate exactly; the build fails otherwise. 0 = record off.
 *
 *          Producer rates come from the hardware configuration
 *          (AMS_DataTypes.h, checked against the .ioc). The GPS rate is
 *          set in the u-blox receiver itself, not here (the team configures
 *          the NEO-M9N, RMC only): the log keeps every N-th RMC sentence.
 *
 *          LiveLink (live view over USART3) has its own, independent rates
 *          in Middleware/AMS_LiveLink_Task.h.
 */

#ifndef AMS_LOG_CONFIG_H_
#define AMS_LOG_CONFIG_H_

#include "AMS_DataTypes.h"   /* ADC1_UPDATE_HZ, ADC2_UPDATE_HZ, BMS_TASK_PERIOD_MS, ... */

/* =========================================================================
 * Producer rates (do not edit here: they follow the hardware / task setup)
 * ========================================================================= */

#define LOG_PRODUCER_ADC_HZ         ADC1_UPDATE_HZ                     /**< 4 Hz   */
#define LOG_PRODUCER_SUSPENSION_HZ  ADC2_UPDATE_HZ                     /**< 100 Hz */
#define LOG_PRODUCER_BMS_HZ         (1000u / BMS_TASK_PERIOD_MS)       /**< 10 Hz  */
#define LOG_PRODUCER_PUMP_HZ        (1000u / ALGORITHMS_TASK_PERIOD_MS)/**< 100 Hz */

/* =========================================================================
 * SD log rates — EDIT THESE
 * ========================================================================= */

/** 0x20 ADC record (12 V, VDDA, MCU temp, coolant in/out, pot, suspension). */
#define LOG_RATE_ADC_HZ             4u
/** 0x21 suspension record (front + rear travel only), for damper analysis. */
#define LOG_RATE_SUSPENSION_HZ      100u
/** 0x40 BMS record (28 cells + 12 NTC raw). Only with TASK_BMS_ENABLE 1. */
#define LOG_RATE_BMS_HZ             10u
/** 0x50 pump record: at this rate AND at once on every duty / mode change. */
#define LOG_RATE_PUMP_HZ            1u
/** 0x30 GPS RMC record: keep 1 of every N RMC sentences (1 = all of them). */
#define LOG_GPS_EVERY_N_RMC         1u
/** 0x10 CAN record: every received frame, raw (Sevcon TPDO1-4 at 50 Hz each,
 *  IVT-S I 50 Hz, As 10 Hz, T 1 Hz: ~260 frames/s, ~5 KB/s). 1 = on, 0 = off. */
#define LOG_CAN_FRAMES_ENABLE       1u

/* =========================================================================
 * Derived dividers (do not edit): keep 1 of every N producer samples
 * ========================================================================= */

#define LOG_DIVIDER(producer_hz, rate_hz)  (((rate_hz) == 0u) ? 0u : ((producer_hz) / (rate_hz)))

#define LOG_DIVIDER_ADC         LOG_DIVIDER(LOG_PRODUCER_ADC_HZ,        LOG_RATE_ADC_HZ)
#define LOG_DIVIDER_SUSPENSION  LOG_DIVIDER(LOG_PRODUCER_SUSPENSION_HZ, LOG_RATE_SUSPENSION_HZ)
#define LOG_DIVIDER_BMS         LOG_DIVIDER(LOG_PRODUCER_BMS_HZ,        LOG_RATE_BMS_HZ)
#define LOG_DIVIDER_PUMP        LOG_DIVIDER(LOG_PRODUCER_PUMP_HZ,       LOG_RATE_PUMP_HZ)
#define LOG_DIVIDER_GPS         LOG_GPS_EVERY_N_RMC

/** A log rate must be 0 (off) or divide its producer rate exactly. */
#define LOG_RATE_IS_VALID(producer_hz, rate_hz) \
    (((rate_hz) == 0u) || (((rate_hz) <= (producer_hz)) && (((producer_hz) % (rate_hz)) == 0u)))

_Static_assert(LOG_RATE_IS_VALID(LOG_PRODUCER_ADC_HZ, LOG_RATE_ADC_HZ),
               "LOG_RATE_ADC_HZ must be 0 or divide the ADC1 update rate (4 Hz): 1, 2, 4");
_Static_assert(LOG_RATE_IS_VALID(LOG_PRODUCER_SUSPENSION_HZ, LOG_RATE_SUSPENSION_HZ),
               "LOG_RATE_SUSPENSION_HZ must be 0 or divide 100 Hz: 1, 2, 4, 5, 10, 20, 25, 50, 100");
_Static_assert(LOG_RATE_IS_VALID(LOG_PRODUCER_BMS_HZ, LOG_RATE_BMS_HZ),
               "LOG_RATE_BMS_HZ must be 0 or divide the BMS task rate (10 Hz): 1, 2, 5, 10");
_Static_assert(LOG_RATE_IS_VALID(LOG_PRODUCER_PUMP_HZ, LOG_RATE_PUMP_HZ),
               "LOG_RATE_PUMP_HZ must be 0 or divide 100 Hz: 1, 2, 4, 5, 10, 20, 25, 50, 100");
_Static_assert(LOG_GPS_EVERY_N_RMC <= 65535u, "LOG_GPS_EVERY_N_RMC: 0 = off, 1 = every RMC, N = 1 of N");

#endif /* AMS_LOG_CONFIG_H_ */
