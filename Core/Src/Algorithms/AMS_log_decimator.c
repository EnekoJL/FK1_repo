/**
 * @file    AMS_log_decimator.c
 * @brief   Keep 1 of every N samples. See AMS_log_decimator.h. NO HAL or FreeRTOS calls.
 */

#include "Algorithms/AMS_log_decimator.h"
#include <stddef.h>

void vd_LogDecim_Init(LogDecimator_t *p_decim, uint16_t ui16_divider)
{
    if (p_decim == NULL) {
        return;
    }
    p_decim->ui16_divider = ui16_divider;
    p_decim->ui16_count   = 0U;
}

bool b_LogDecim_Tick(LogDecimator_t *p_decim)
{
    if ((p_decim == NULL) || (p_decim->ui16_divider == 0U)) {
        return false;
    }
    const bool b_keep = (p_decim->ui16_count == 0U);
    p_decim->ui16_count++;
    if (p_decim->ui16_count >= p_decim->ui16_divider) {
        p_decim->ui16_count = 0U;
    }
    return b_keep;
}
