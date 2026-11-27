/**
 * @file    AMS_button_press.h
 * @brief   Short / long press classifier for one already-debounced button.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency. Input is
 *          the DEBOUNCED logical level (b_IO_IsActive(), true = pressed).
 *
 *            SHORT: released before ui32_long_ms -> reported on release.
 *            LONG:  held for ui32_long_ms -> reported at that moment, without
 *                   waiting for the release; the release then reports nothing.
 *
 *          A button already held when vd_ButtonPress_Init() runs (e.g. still
 *          held after the power-on recovery-mode check) is ignored until it
 *          is released: it reports neither SHORT nor LONG.
 */
#ifndef ALGORITHMS_BUTTON_PRESS_H_
#define ALGORITHMS_BUTTON_PRESS_H_

#include <stdint.h>
#include <stdbool.h>

#define BUTTON_LONG_PRESS_MS  1000u  /**< hold time for a LONG press */

typedef enum {
    BUTTON_EVENT_NONE  = 0,
    BUTTON_EVENT_SHORT = 1,
    BUTTON_EVENT_LONG  = 2,
} AMS_ButtonEvent_t;

/** @brief State of one button. One instance per button, owned by its caller. */
typedef struct {
    bool     b_pressed;               /**< level seen on the last call        */
    bool     b_long_sent;             /**< LONG already reported this press   */
    bool     b_locked;                /**< held at init: ignore until release */
    uint32_t ui32_pressed_since_ms;   /**< when the current press started     */
} AMS_ButtonPress_t;

/**
 * @brief Seeds the state. @p b_active_now = the debounced level right now;
 *        true locks the button until it is released. NULL ignored.
 */
void vd_ButtonPress_Init(AMS_ButtonPress_t *p_state, bool b_active_now);

/**
 * @brief  Feeds one sample (call every loop cycle).
 * @param  p_state       Button state, updated in place.
 * @param  b_active      Debounced level now (true = pressed).
 * @param  ui32_now_ms   Current time in ms (wrap-around safe).
 * @param  ui32_long_ms  Hold time for LONG, e.g. BUTTON_LONG_PRESS_MS.
 * @retval BUTTON_EVENT_NONE (also for a NULL state), _SHORT or _LONG.
 */
AMS_ButtonEvent_t e_ButtonPress_Update(AMS_ButtonPress_t *p_state, bool b_active,
                                       uint32_t ui32_now_ms, uint32_t ui32_long_ms);

#endif /* ALGORITHMS_BUTTON_PRESS_H_ */
