/**
 * @file    AMS_adc_driver.c
 * @brief   ADC driver: DMA acquisition + ISR-safe raw shadow buffer.
 *
 * ISR/Task split
 * --------------
 * HAL_ADC_ConvCpltCallback (ISR context)
 *   → averages the DMA buffer into s_shadow (vd_AdcAvg_Interleaved, pure)
 *   → notifies the ADC task via vTaskNotifyGiveFromISR
 *   (DMA streams are circular — no restart needed, they keep running)
 *
 * b_AMS_ADC_PopRawShadow (task context)
 *   → atomically copies s_shadow under a critical section
 *   → returns the snapshot to the caller (no mutex, no RTOS blocking)
 *
 * The Broker is NEVER touched from ISR context.
 *
 * @author  Eneko Juanena
 * @date    6 de Marzo de 2026
 */

#include "Drivers_Custom/AMS_adc_driver.h"
#include "Algorithms/AMS_adc_average.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stddef.h>
#include <string.h>

/* ====================== PRIVATE VARIABLES ============================== */

static ADC_HandleTypeDef *p_hadc1 = NULL;

/** ADC1: 3-channel scan [12 V battery | temperature | VREFINT] x ADC_SAMPLE_COUNT.
 *  DMA layout: [bat0, temp0, vref0, bat1, ...]. Indices: AMS_DataTypes.h
 *  (must match the ranks in Testing_FK1.ioc).
 */
static uint16_t s_dma_buffer_adc1[ADC_SAMPLE_COUNT * ADC1_NUM_CHANNELS];

/** Shadow buffer written by the ISR, read atomically by the task. */
static volatile ADC_RawShadow_t s_shadow = {0};
static volatile bool            b_shadow_ready = false;

/** Handle of the ADC task — set once by vd_AMS_ADC_RegisterTask(). */
static TaskHandle_t s_adc_task_handle = NULL;

/* ====================== PUBLIC API ===================================== */

void vd_AMS_ADC_Init(ADC_HandleTypeDef *phadc1,
                     TIM_HandleTypeDef *phtim_adc1_trig)
{
    if ((phadc1 == NULL) || (phtim_adc1_trig == NULL)) {
        return;
    }
    p_hadc1 = phadc1;
    HAL_ADC_Start_DMA(phadc1, (uint32_t *)s_dma_buffer_adc1,
                      ADC_SAMPLE_COUNT * ADC1_NUM_CHANNELS);
    HAL_TIM_Base_Start(phtim_adc1_trig);
}

void vd_AMS_ADC_RegisterTask(TaskHandle_t task_handle)
{
    s_adc_task_handle = task_handle;
}

bool b_AMS_ADC_PopRawShadow(ADC_RawShadow_t *p_out)
{
    if (p_out == NULL) {
        return false;
    }

    /* Atomic copy: disable interrupts for the minimum time needed to read
     * the three 16-bit fields, the update mask and the ready flag — no RTOS blocking here. */
    taskENTER_CRITICAL();
    const bool b_has_data = b_shadow_ready;
    if (b_has_data) {
        *p_out = (ADC_RawShadow_t) {
            .adc1_battery_raw  = s_shadow.adc1_battery_raw,
            .adc1_temp_raw     = s_shadow.adc1_temp_raw,
            .adc1_vrefint_raw  = s_shadow.adc1_vrefint_raw,
            .ui8_updated_mask  = s_shadow.ui8_updated_mask,
        };
        s_shadow.ui8_updated_mask = 0U;
        b_shadow_ready = false;
    }
    taskEXIT_CRITICAL();

    return b_has_data;
}

/* ====================== HAL CALLBACK (ISR CONTEXT) ===================== */

/**
 * @brief  DMA conversion-complete callback.
 *         Runs in ISR context — NO Broker calls, NO mutex, NO osDelay.
 *         Writes averaged raw counts to the shadow buffer and wakes the task.
 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    BaseType_t b_higher_priority_task_woken = pdFALSE;

    /* --- ADC1: 3-channel interleaved scan (battery | temp | VREFINT) --- */
    if (hadc == p_hadc1) {
        uint16_t avg[ADC1_NUM_CHANNELS];
        vd_AdcAvg_Interleaved(s_dma_buffer_adc1, ADC_SAMPLE_COUNT, ADC1_NUM_CHANNELS, avg);
        s_shadow.adc1_battery_raw        = avg[ADC1_IDX_BATTERY];
        s_shadow.adc1_temp_raw           = avg[ADC1_IDX_TEMP_SENSOR];
        s_shadow.adc1_vrefint_raw        = avg[ADC1_IDX_VREFINT];
        s_shadow.ui8_updated_mask       |= ADC_SHADOW_ADC1_UPDATED;
    } else {
        return; /* Unknown ADC — nothing to do. */
    }

    /* Mark shadow as ready and wake the ADC task immediately. */
    b_shadow_ready = true;

    if (s_adc_task_handle != NULL) {
        vTaskNotifyGiveFromISR(s_adc_task_handle, &b_higher_priority_task_woken);
        portYIELD_FROM_ISR(b_higher_priority_task_woken);
    }
}
