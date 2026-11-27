/**
 * @file    AMS_ADC_Task.c
 * @brief   RTOS task for ADC acquisition and physical-unit conversion.
 *
 * Copied from AMS_GitHub and trimmed for Testing_FK1: ADC1 only (12 V battery
 * on PB1, MCU temperature, VREFINT). No coolant NTCs, no ADC2 (suspension,
 * pump pot): those fields stay at their Broker init value (0 / sentinel).
 *
 * Execution model
 * ---------------
 * The task blocks indefinitely on ulTaskNotifyTake(), which is signalled by
 * HAL_ADC_ConvCpltCallback (ISR) via vTaskNotifyGiveFromISR.
 * On each wake-up the task:
 *   1. Pops the raw shadow buffer (ISR-safe atomic copy, no mutex).
 *   2. Reads the current Broker ADC state (mutex-protected, task context).
 *   3. Runs the voltage and physical-unit algorithms (AMS_sensors.c).
 *   4. Writes the updated structs back to the Broker (mutex-protected).
 *   5. SD log: the ADC record (0x20) at the AMS_LogConfig.h rate.
 *
 * There is no osDelay — the task is purely event-driven.
 */

#include "Middleware/AMS_ADC_Task.h"
#include "Middleware/AMS_DataBroker.h"
#include "Algorithms/AMS_sensors.h"
#include "Drivers_Custom/AMS_adc_driver.h"
#include "Algorithms/AMS_log_decimator.h"
#include "Algorithms/AMS_log_payloads.h"
#include "Middleware/AMS_Logger_Task.h"
#include "AMS_LogConfig.h"
#include "FreeRTOS.h"
#include "task.h"

/* ====================== SD LOG ========================================= */

static LogDecimator_t s_log_adc;   /**< 0x20, LOG_RATE_ADC_HZ */

/** SD black box, after the Broker writes (never while holding a mutex).
 *  false from the logger = not recording or SD stall. */
static void prv_log_samples(const AMS_ADC_Data_t *p_adc, const Vehicle_Data_t *p_vehicle)
{
    if (b_LogDecim_Tick(&s_log_adc)) {
        const LogPayloadAdc_t log_adc = LogPayload_FromAdc(p_adc, p_vehicle);
        (void)b_Logger_WriteEvent(LOG_SRC_SENSORS_ADC, &log_adc, (uint8_t)sizeof(log_adc));
    }
}

/** Raw counts -> mV (VDDA-compensated) and MCU temperature. */
static void prv_convert(const ADC_RawShadow_t *p_shadow, AMS_ADC_Data_t *p_adc)
{
    p_adc->ui16_adc1_filtered_raw = p_shadow->adc1_battery_raw;
    p_adc->ui16_temp_sensor_raw   = p_shadow->adc1_temp_raw;
    p_adc->ui16_vrefint_raw       = p_shadow->adc1_vrefint_raw;

    /* Factory ROM calibration read here and passed in: keeps AMS_sensors.c
     * pure (host-testable). */
    const uint16_t ui16_vrefint_cal = *AMS_VREFINT_CAL_ADDR;
    const uint16_t ui16_ts_cal1     = *TS_CAL1_ADDR;
    const uint16_t ui16_ts_cal2     = *TS_CAL2_ADDR;

    const uint32_t ui32_vdda_mV = ui32_Sensors_CalcVddaMv(p_adc->ui16_vrefint_raw, ui16_vrefint_cal);
    p_adc->ui32_vdda_actual_mV  = ui32_vdda_mV;
    p_adc->ui32_voltage_adc1_mV = ui32_Sensors_CountsToMv(p_adc->ui16_adc1_filtered_raw, ui32_vdda_mV);
    p_adc->i32_mcu_temp_cC      = i32_Sensors_CalcMcuTempCc(p_adc->ui16_temp_sensor_raw, ui32_vdda_mV,
                                                            ui16_ts_cal1, ui16_ts_cal2);
}

/* ====================== TASK INIT ====================================== */

void vd_ADC_Task_Init(ADC_HandleTypeDef *phadc1,
                      TIM_HandleTypeDef *phtim_adc1_trig)
{
    vd_AMS_ADC_Init(phadc1, phtim_adc1_trig);
    vd_LogDecim_Init(&s_log_adc, (uint16_t)LOG_DIVIDER_ADC);

    /* Register this task so the ISR can wake it directly. */
    vd_AMS_ADC_RegisterTask(xTaskGetCurrentTaskHandle());
}

/* ====================== TASK LOOP ====================================== */

void vd_ADC_Manager_TaskProcess(void)
{
    ADC_RawShadow_t shadow;
    AMS_ADC_Data_t  local_adc;
    Vehicle_Data_t  local_veh;

    for (;;) {
        /* Block until the ISR signals that a new DMA batch is ready. */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (!b_AMS_ADC_PopRawShadow(&shadow)) {
            continue; /* Spurious wake — nothing to process. */
        }
        if (!b_Broker_Get_ADCData(&local_adc)) {
            continue;
        }

        prv_convert(&shadow, &local_adc);

        /* Sole writer of Vehicle_Data_t: every field is recomputed (12 V from
         * ADC1; suspension travel from 0 mV = not fitted on Testing_FK1). */
        vd_Sensors_CalcVehicleSignals(&local_adc, &local_veh);

        (void)b_Broker_Update_ADCData(&local_adc);
        (void)b_Broker_Update_VehicleState(&local_veh);
        prv_log_samples(&local_adc, &local_veh);
    }
}
