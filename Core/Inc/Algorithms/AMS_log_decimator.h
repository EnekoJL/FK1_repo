/**
 * @file    AMS_log_decimator.h
 * @brief   Keep 1 of every N samples for the SD log (AMS_LogConfig.h).
 *          Pure: no HAL, no FreeRTOS. The state is owned by the caller.
 *
 *          Divider 0 = never log, 1 = every sample, N = the 1st sample and
 *          then every N-th one (1st, N+1-th, 2N+1-th, ...), so a record
 *          appears as soon as data exists.
 */

#ifndef AMS_LOG_DECIMATOR_H_
#define AMS_LOG_DECIMATOR_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t ui16_divider;  /**< 0 = off, N = keep 1 of N           */
    uint16_t ui16_count;    /**< Samples seen since the last kept one */
} LogDecimator_t;

/** @brief Sets the divider and restarts the count (next sample is kept). NULL = no-op. */
void vd_LogDecim_Init(LogDecimator_t *p_decim, uint16_t ui16_divider);

/**
 * @brief  Counts one new sample.
 * @return true = log this sample. false = skip it, divider 0, or NULL.
 */
bool b_LogDecim_Tick(LogDecimator_t *p_decim);

#endif /* AMS_LOG_DECIMATOR_H_ */
