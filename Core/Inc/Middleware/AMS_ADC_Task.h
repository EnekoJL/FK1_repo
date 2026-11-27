/**
 * @file    AMS_ADC_Task.h
 * @brief   RTOS Task API for processing bare-metal ADC conversions.
 *
 * Usage (from main.c task entry):
 *   void ADC_Start(void *argument) {
 *       vd_ADC_Task_Init(&hadc1, &htim2);
 *       vd_ADC_Manager_TaskProcess();
 *   }
 */

#ifndef MIDDLEWARE_AMS_ADC_TASK_H_
#define MIDDLEWARE_AMS_ADC_TASK_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/**
 * @brief Initializes the ADC hardware layer for this task.
 *        Starts the ADC1 DMA transfer and its trigger timer (Testing_FK1:
 *        ADC1 only). Must be called once at the start of ADC_Start().
 *
 * @param phadc1           ADC1 handle (12 V battery, MCU temp, VREFINT).
 * @param phtim_adc1_trig  TIM2 handle (ADC1 trigger timer, 40 Hz).
 */
void vd_ADC_Task_Init(ADC_HandleTypeDef *phadc1,
                      TIM_HandleTypeDef *phtim_adc1_trig);

/**
 * @brief Infinite RTOS loop: reads filtered ADC data from the Broker,
 *        applies physical-unit algorithms, and writes results back.
 *        Must be called from ADC_Start() after vd_ADC_Task_Init().
 */
void vd_ADC_Manager_TaskProcess(void);

#ifdef __cplusplus
}
#endif

#endif /* MIDDLEWARE_AMS_ADC_TASK_H_ */
