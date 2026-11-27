/**
 * @file    AMS_cell_stats.c
 * @brief   See AMS_cell_stats.h. NO HAL or FreeRTOS calls in this file.
 */

#include "Algorithms/AMS_cell_stats.h"
#include <stddef.h>
#include <string.h>

void vd_CellStats_Compute(const uint16_t *p_cell_mV,
                          uint8_t ui8_count,
                          AMS_CellVoltageStats_t *p_out)
{
    if (p_out == NULL) {
        return;
    }
    memset(p_out, 0, sizeof(*p_out));
    if (p_cell_mV == NULL || ui8_count == 0u) {
        return;
    }

    uint32_t ui32_sum_mV = 0u;
    p_out->ui16_min_mV = 0xFFFFu;
    for (uint8_t i = 0u; i < ui8_count; i++) {
        const uint16_t ui16_mV = p_cell_mV[i];
        if (ui16_mV < p_out->ui16_min_mV) { p_out->ui16_min_mV = ui16_mV; p_out->ui8_min_cell_id = i; }
        if (ui16_mV > p_out->ui16_max_mV) { p_out->ui16_max_mV = ui16_mV; p_out->ui8_max_cell_id = i; }
        ui32_sum_mV += ui16_mV;
    }
    p_out->ui16_mean_mV = (uint16_t)((ui32_sum_mV + ui8_count / 2u) / ui8_count);
}
