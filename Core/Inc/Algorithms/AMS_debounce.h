/**
 * @file    AMS_debounce.h
 * @brief   Time-based debounce + edge detection for one digital input.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency, so it is
 *          host-testable. Works on the LOGICAL level (true = active), so it
 *          never needs to know a pin's electrical polarity.
 *
 *          Time-based, not sample-count based: the caller's loop period is
 *          not fixed (osDelay + Broker mutex waits), so "N equal samples" would
 *          mean a different time on every iteration.
 */
#ifndef ALGORITHMS_DEBOUNCE_H_
#define ALGORITHMS_DEBOUNCE_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    DEBOUNCE_EDGE_NONE        = 0,
    DEBOUNCE_EDGE_ACTIVATED   = 1,  /**< Became active (button: pressed)    */
    DEBOUNCE_EDGE_DEACTIVATED = 2,  /**< Became inactive (button: released) */
} AMS_DebounceEdge_t;

/**
 * @brief State of one debounced input. One instance per input, owned by
 *        whoever calls e_Debounce_Update() for it.
 */
typedef struct {
    bool     b_stable_active;          /**< Debounced (published) level     */
    bool     b_candidate_active;       /**< Raw level seen on the last call */
    uint32_t ui32_candidate_since_ms;  /**< When the raw level last changed */
} AMS_DebounceState_t;

/**
 * @brief Seeds the state with the current raw level. The boot level is
 *        accepted as-is and produces NO edge (a button held at power-up is
 *        not a press).
 */
void vd_Debounce_Init(AMS_DebounceState_t *p_state, bool b_raw_active, uint32_t ui32_now_ms);

/**
 * @brief Feeds one raw sample. Reports an edge only after the new level has
 *        stayed unchanged for ui16_stable_ms, and exactly once per change.
 *
 * @param  p_state         Input state, updated in place.
 * @param  b_raw_active    Raw logical level right now (true = active).
 * @param  ui32_now_ms     Current time in ms (wrap-around safe).
 * @param  ui16_stable_ms  Required stable time; 0 = no debounce.
 * @retval DEBOUNCE_EDGE_NONE (also for a NULL state), _ACTIVATED or _DEACTIVATED.
 */
AMS_DebounceEdge_t e_Debounce_Update(AMS_DebounceState_t *p_state, bool b_raw_active,
                                     uint32_t ui32_now_ms, uint16_t ui16_stable_ms);

#endif /* ALGORITHMS_DEBOUNCE_H_ */
