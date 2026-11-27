/**
 * @file    AMS_record_control.c
 * @brief   Decides whether the SD logger should be recording.
 *          See AMS_record_control.h.
 */
#include "Algorithms/AMS_record_control.h"
#include <stddef.h>

void vd_RecordCtrl_Init(AMS_RecordCtrl_t *p_ctrl)
{
    if (p_ctrl != NULL) {
        p_ctrl->b_armed = false;
    }
}

bool b_RecordCtrl_Update(AMS_RecordCtrl_t *p_ctrl, bool b_button_pressed)
{
    if (p_ctrl == NULL) {
        return false;
    }
    if (b_button_pressed) {
        p_ctrl->b_armed = !p_ctrl->b_armed;
    }

    return p_ctrl->b_armed;
}

bool b_RecordCtrl_IsArmed(const AMS_RecordCtrl_t *p_ctrl)
{
    return (p_ctrl != NULL) && p_ctrl->b_armed;
}
