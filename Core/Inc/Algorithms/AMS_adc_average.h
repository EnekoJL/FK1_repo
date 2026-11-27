/**
 * @file    AMS_adc_average.h
 * @brief   Averages an interleaved multi-channel ADC DMA buffer.
 *
 *          Pure domain logic — zero HAL/RTOS dependency, so it is unit-tested
 *          on a host. Called from HAL_ADC_ConvCpltCallback (ISR context) in
 *          AMS_adc_driver.c: no blocking, no allocation, bounded loop.
 *
 *          Buffer layout (scan mode, DMA): one sample of every channel, then
 *          the next sample of every channel:
 *            [ch0_s0, ch1_s0, ..., chN_s0, ch0_s1, ch1_s1, ...]
 */
#ifndef ALGORITHMS_ADC_AVERAGE_H_
#define ALGORITHMS_ADC_AVERAGE_H_

#include <stdint.h>

/**
 * @brief  Writes the mean of each channel into p_out[channel].
 *         Integer mean, truncated (same as the previous inline ISR code).
 *         Does nothing if any pointer is NULL or a count is 0.
 * @param  p_buf          Interleaved buffer, ui32_samples * ui32_channels values.
 * @param  ui32_samples   Samples per channel.
 * @param  ui32_channels  Channels in the scan.
 * @param  p_out          ui32_channels results, in scan order.
 */
void vd_AdcAvg_Interleaved(const uint16_t *p_buf,
                           uint32_t ui32_samples,
                           uint32_t ui32_channels,
                           uint16_t *p_out);

#endif /* ALGORITHMS_ADC_AVERAGE_H_ */
