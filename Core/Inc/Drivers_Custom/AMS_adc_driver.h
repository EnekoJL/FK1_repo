/**
 * @file    AMS_adc_driver.h
 * @brief   ADC driver: DMA acquisition + ISR-safe raw shadow buffer.
 *
 * ISR contract
 * ------------
 * HAL_ADC_ConvCpltCallback writes filtered raw counts into a static volatile
 * shadow buffer and wakes the ADC task via xTaskNotifyFromISR.
 * NO Broker calls are made inside the ISR.
 *
 * Task contract
 * -------------
 * After calling vd_AMS_ADC_RegisterTask() once at startup, the task blocks
 * with xTaskNotifyWait.  When it wakes, it calls b_AMS_ADC_PopRawShadow()
 * to obtain a consistent snapshot and then writes to the Broker.
 *
 * @author  Eneko Juanena
 * @date    6 de Marzo de 2026
 */

#ifndef ADC_AMS_H_
#define ADC_AMS_H_

#include "main.h"
#include "AMS_DataTypes.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>

/* ====================== PUBLIC TYPES =================================== */

/**
 * @brief Filtered raw ADC counts produced by the ISR.
 *        Averaged over ADC_SAMPLE_COUNT conversions per channel.
 */
typedef struct {
    uint16_t adc1_battery_raw;   /**< ADC1 CH9  — 12 V battery sense  */
    uint16_t adc1_temp_raw;      /**< ADC1 CH18 — internal temp sensor */
    uint16_t adc1_vrefint_raw;   /**< ADC1 CH17 — VREFINT              */
    uint8_t  ui8_updated_mask;   /**< ADC_SHADOW_ADC*_UPDATED: which ADC finished a batch since the last pop */
} ADC_RawShadow_t;

/** Bits of ADC_RawShadow_t.ui8_updated_mask. */
#define ADC_SHADOW_ADC1_UPDATED  0x01U  /**< New ADC1 batch (ADC1_UPDATE_HZ, 4 Hz)   */

/* ====================== PUBLIC API ===================================== */

/**
 * @brief Starts ADC1 DMA and its trigger timer (Testing_FK1: ADC1 only —
 *        no ADC2 / TIM8: suspension, coolant and pump pot are not fitted).
 *        Must be called once from the ADC task before entering the loop.
 *
 * @param phadc1           ADC1 handle (12 V battery | temp | VREFINT).
 * @param phtim_adc1_trig  TIM2 handle — ADC1 trigger timer (40 Hz).
 */
void vd_AMS_ADC_Init(ADC_HandleTypeDef *phadc1,
                     TIM_HandleTypeDef *phtim_adc1_trig);

/**
 * @brief Registers the ADC task handle so the ISR can wake it.
 *        Must be called from the ADC task before entering the loop,
 *        after vd_AMS_ADC_Init().
 *
 * @param task_handle  Handle of the calling FreeRTOS task.
 */
void vd_AMS_ADC_RegisterTask(TaskHandle_t task_handle);

/**
 * @brief Atomically copies the ISR shadow buffer into @p p_out and
 *        clears the internal ready flag.
 *        Safe to call from task context only (uses a critical section,
 *        NOT a mutex).
 *
 * @param p_out  Destination for the raw shadow snapshot.
 * @return true  New data was available and copied.
 * @return false p_out is NULL or no new data since last pop.
 */
bool b_AMS_ADC_PopRawShadow(ADC_RawShadow_t *p_out);

#endif /* ADC_AMS_H_ */
