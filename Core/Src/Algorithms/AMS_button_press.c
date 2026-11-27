/**
 * @file    AMS_button_press.c
 * @brief   Short / long press classifier. See AMS_button_press.h.
 *          NO HAL or FreeRTOS calls.
 */
#include "Algorithms/AMS_button_press.h"
#include <stddef.h>

void vd_ButtonPress_Init(AMS_ButtonPress_t *p_state, bool b_active_now)
{
    if (p_state != NULL) {
        p_state->b_pressed             = false;
        p_state->b_long_sent           = false;
        p_state->b_locked              = b_active_now;
        p_state->ui32_pressed_since_ms = 0u;
    }
}

AMS_ButtonEvent_t e_ButtonPress_Update(AMS_ButtonPress_t *p_state, bool b_active,
                                       uint32_t ui32_now_ms, uint32_t ui32_long_ms)
{
    if (p_state == NULL) {
        return BUTTON_EVENT_NONE;
    }
    if (p_state->b_locked) {
        p_state->b_locked = b_active;   /* unlocks on the first release */
        return BUTTON_EVENT_NONE;
    }
    if (b_active && !p_state->b_pressed) {           /* press starts */
        p_state->b_pressed             = true;
        p_state->b_long_sent           = false;
        p_state->ui32_pressed_since_ms = ui32_now_ms;
    }
    if (b_active) {                                  /* held */
        if (!p_state->b_long_sent && ((ui32_now_ms - p_state->ui32_pressed_since_ms) >= ui32_long_ms)) {
            p_state->b_long_sent = true;
            return BUTTON_EVENT_LONG;
        }
        return BUTTON_EVENT_NONE;
    }
    if (p_state->b_pressed) {                        /* released */
        p_state->b_pressed = false;
        return p_state->b_long_sent ? BUTTON_EVENT_NONE : BUTTON_EVENT_SHORT;
    }
    return BUTTON_EVENT_NONE;
}
