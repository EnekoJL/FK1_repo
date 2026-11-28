/**
 * @file    AMS_recovery.c
 * @brief   See AMS_recovery.h. NO HAL or FreeRTOS calls in this file.
 */

#include "Algorithms/AMS_recovery.h"
#include <stddef.h>

void vd_HoldDetector_Init(AMS_HoldDetector_t *p_det, uint32_t ui32_hold_ms, bool b_require_release)
{
    if (p_det == NULL) {
        return;
    }
    p_det->ui32_hold_ms        = ui32_hold_ms;
    p_det->ui32_press_start_ms = 0u;
    p_det->b_pressed           = false;
    p_det->b_fired             = false;
    p_det->b_armed             = !b_require_release;
}

bool b_HoldDetector_Update(AMS_HoldDetector_t *p_det, bool b_pressed, uint32_t ui32_now_ms)
{
    if (p_det == NULL) {
        return false;
    }

    if (!b_pressed) {
        p_det->b_armed   = true;
        p_det->b_pressed = false;
        p_det->b_fired   = false;
        return false;
    }
    if (!p_det->b_armed) {
        return false;   /* still the press held from before: ignore it */
    }

    if (!p_det->b_pressed) {
        p_det->b_pressed           = true;
        p_det->ui32_press_start_ms = ui32_now_ms;
    }
    if (!p_det->b_fired && (ui32_now_ms - p_det->ui32_press_start_ms) >= p_det->ui32_hold_ms) {
        p_det->b_fired = true;
        return true;
    }
    return false;
}

AMS_RecoveryBoot_t e_Recovery_BootStep(AMS_HoldDetector_t *p_det, bool b_pressed, uint32_t ui32_now_ms)
{
    if (p_det == NULL || !b_pressed) {
        return RECOVERY_BOOT_NORMAL;
    }
    return b_HoldDetector_Update(p_det, true, ui32_now_ms) ? RECOVERY_BOOT_ENTER : RECOVERY_BOOT_WAIT;
}

AMS_RecoveryLeds_t RecoveryLeds_FromStatus(bool b_usb_configured, bool b_activity,
                                           bool b_sd_error, uint32_t ui32_now_ms)
{
    AMS_RecoveryLeds_t leds = {
        .b_blue   = ((ui32_now_ms / RECOVERY_BLINK_HALF_MS) % 2u) == 0u,
        .b_green  = b_usb_configured,
        .b_orange = b_activity,
        .b_red    = b_sd_error,
    };
    return leds;
}
