/**
 * @file    AMS_debounce.c
 * @brief   Time-based debounce + edge detection. See AMS_debounce.h.
 */
#include "Algorithms/AMS_debounce.h"
#include <stddef.h>

void vd_Debounce_Init(AMS_DebounceState_t *p_state, bool b_raw_active, uint32_t ui32_now_ms)
{
    if (p_state == NULL) {
        return;
    }
    p_state->b_stable_active         = b_raw_active;
    p_state->b_candidate_active      = b_raw_active;
    p_state->ui32_candidate_since_ms = ui32_now_ms;
}

AMS_DebounceEdge_t e_Debounce_Update(AMS_DebounceState_t *p_state, bool b_raw_active,
                                     uint32_t ui32_now_ms, uint16_t ui16_stable_ms)
{
    if (p_state == NULL) {
        return DEBOUNCE_EDGE_NONE;
    }

    /* 1. Raw level changed: restart the stability timer */
    if (b_raw_active != p_state->b_candidate_active) {
        p_state->b_candidate_active      = b_raw_active;
        p_state->ui32_candidate_since_ms = ui32_now_ms;
    }

    /* 2. Candidate already published: nothing new */
    if (p_state->b_candidate_active == p_state->b_stable_active) {
        return DEBOUNCE_EDGE_NONE;
    }

    /* 3. Not stable long enough yet. Unsigned subtraction is wrap-safe. */
    if ((uint32_t)(ui32_now_ms - p_state->ui32_candidate_since_ms) < (uint32_t)ui16_stable_ms) {
        return DEBOUNCE_EDGE_NONE;
    }

    /* 4. Stable for the full window: publish exactly one edge */
    p_state->b_stable_active = p_state->b_candidate_active;
    return p_state->b_stable_active ? DEBOUNCE_EDGE_ACTIVATED : DEBOUNCE_EDGE_DEACTIVATED;
}
