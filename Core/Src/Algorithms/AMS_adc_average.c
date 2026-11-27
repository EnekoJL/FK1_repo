/**
 * @file    AMS_adc_average.c
 * @brief   Averages an interleaved multi-channel ADC DMA buffer.
 *          See AMS_adc_average.h. NO HAL or FreeRTOS calls in this file.
 */

#include "Algorithms/AMS_adc_average.h"
#include <stddef.h>

void vd_AdcAvg_Interleaved(const uint16_t *p_buf,
                           uint32_t ui32_samples,
                           uint32_t ui32_channels,
                           uint16_t *p_out)
{
    if (p_buf == NULL || p_out == NULL || ui32_samples == 0u || ui32_channels == 0u) {
        return;
    }

    for (uint32_t ch = 0u; ch < ui32_channels; ch++) {
        /* 12-bit counts: 4095 * 2^20 samples still fits in 32 bits. */
        uint32_t ui32_sum = 0u;
        for (uint32_t s = 0u; s < ui32_samples; s++) {
            ui32_sum += p_buf[s * ui32_channels + ch];
        }
        p_out[ch] = (uint16_t)(ui32_sum / ui32_samples);
    }
}
