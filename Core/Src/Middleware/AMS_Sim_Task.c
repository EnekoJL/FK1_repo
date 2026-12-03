/**
 * @file    AMS_Sim_Task.c
 * @brief   BENCH ONLY simulated data source. See AMS_Sim_Task.h.
 *
 *          Orchestration only: the session model is Algorithms/AMS_sim_lap.c,
 *          the CAN frames Algorithms/AMS_sim_can.c, the SD payloads
 *          Algorithms/AMS_log_payloads.c.
 */

#include "Middleware/AMS_Sim_Task.h"
#include <string.h>
#include "AMS_log.h"                   /* AMS_LOG_ERROR (always) */
#include "AMS_LogConfig.h"
#include "AMS_CanConfig.h"
#include "cmsis_os.h"
#include "Middleware/AMS_DataBroker.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Middleware/AMS_CAN_Task.h"
#include "Algorithms/AMS_sim_can.h"
#include "Algorithms/AMS_log_payloads.h"
#include "Algorithms/AMS_log_decimator.h"

enum { PRV_IVT_I = 0, PRV_IVT_T, PRV_IVT_AS };

static AMS_Sim_State_t s_sim;
static LogDecimator_t  s_log_adc;
static LogDecimator_t  s_log_gps;
static LogDecimator_t  s_log_bms;

static void prv_post_frame(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc)
{
    if (b_CAN_RxQueue_Post(ui32_id, p_data, ui8_dlc)) {
        s_sim.ui32_can_frames++;
    } else {
        s_sim.ui32_can_drops++;
    }
}

static void prv_post_ivt(uint8_t ui8_channel, uint32_t ui32_id, uint8_t ui8_mux, int32_t i32_value)
{
    uint8_t aui8_data[CAN_IVT_RESULT_DLC];
    vd_SimCan_EncodeIvt(ui8_mux, s_sim.aui8_ivt_counter[ui8_channel], 0u, i32_value, aui8_data);
    s_sim.aui8_ivt_counter[ui8_channel] = (uint8_t)((s_sim.aui8_ivt_counter[ui8_channel] + 1u) & CAN_IVT_COUNTER_MASK);
    prv_post_frame(ui32_id, aui8_data, (uint8_t)CAN_IVT_RESULT_DLC);
}

/** The frames due this cycle, in the order the bus would carry them. */
static void prv_publish_can(void)
{
    static const uint32_t aui32_tpdo_ids[4] = {
        CAN_ID_SEVCON_TPDO1, CAN_ID_SEVCON_TPDO2, CAN_ID_SEVCON_TPDO3, CAN_ID_SEVCON_TPDO4
    };
    AMS_Powertrain_Data_t pt;
    int32_t i32_current_mA;
    int16_t i16_temp_cC;
    int32_t i32_charge_As;
    vd_SimLap_FillPowertrain(&s_sim.lap, &pt);
    vd_SimLap_FillIvt(&s_sim.lap, &i32_current_mA, &i16_temp_cC, &i32_charge_As);

    if ((s_sim.ui32_cycles % SIM_CAN_EVERY_N) == 0u) {
        for (uint32_t ui32_i = 0u; ui32_i < 4u; ui32_i++) {
            uint8_t aui8_data[CAN_MAX_DLC];
            const uint8_t ui8_dlc = ui8_SimCan_EncodeSevcon(aui32_tpdo_ids[ui32_i], &pt, aui8_data);
            if (ui8_dlc > 0U) {
                prv_post_frame(aui32_tpdo_ids[ui32_i], aui8_data, ui8_dlc);
            }
        }
        prv_post_ivt(PRV_IVT_I, CAN_ID_IVT_RESULT_I, CAN_IVT_MUX_CURRENT, i32_current_mA);
    }
    if ((s_sim.ui32_cycles % SIM_IVT_AS_EVERY_N) == 0u) {
        prv_post_ivt(PRV_IVT_AS, CAN_ID_IVT_RESULT_AS, CAN_IVT_MUX_CHARGE, i32_charge_As);
    }
    if ((s_sim.ui32_cycles % SIM_IVT_T_EVERY_N) == 0u) {
        prv_post_ivt(PRV_IVT_T, CAN_ID_IVT_RESULT_T, CAN_IVT_MUX_TEMPERATURE, (int32_t)i16_temp_cC / 10);   /* 0.1 degC */
    }
}

/** As AMS_ADC_Task: read the Broker ADC state, update what Testing_FK1 measures, write back. */
static void prv_publish_adc(void)
{
    AMS_ADC_Data_t adc;
    Vehicle_Data_t vehicle;
    if (!b_Broker_Get_ADCData(&adc)) {
        return;   /* counted by the Broker */
    }
    vd_SimLap_FillAdc(&s_sim.lap, &adc, &vehicle);
    (void)b_Broker_Update_ADCData(&adc);
    (void)b_Broker_Update_VehicleState(&vehicle);
    if (b_LogDecim_Tick(&s_log_adc)) {
        const LogPayloadAdc_t log = LogPayload_FromAdc(&adc, &vehicle);
        (void)b_Logger_WriteEvent((uint8_t)LOG_SRC_SENSORS_ADC, &log, (uint8_t)sizeof(log));
    }
}

static void prv_publish_gps(uint32_t ui32_now_ms)
{
    GPS_Data_t gps;
    vd_SimLap_FillGps(&s_sim.lap, ui32_now_ms, &gps);
    (void)b_Broker_Update_GPSData(&gps);
    if (b_LogDecim_Tick(&s_log_gps)) {
        const LogPayloadGps_t log = LogPayload_FromGps(&gps);
        (void)b_Logger_WriteEvent((uint8_t)LOG_SRC_GPS_RMC, &log, (uint8_t)sizeof(log));
    }
}

static void prv_publish_bms(void)
{
    AMS_BMS_Data_t bms;
    vd_SimLap_FillBms(&s_sim.lap, &bms);
    (void)b_Broker_Update_BMSData(&bms);
    if (b_LogDecim_Tick(&s_log_bms)) {
        const LogPayloadBms_t log = LogPayload_FromBms(&bms);
        (void)b_Logger_WriteEvent((uint8_t)LOG_SRC_BMS_SPI, &log, (uint8_t)sizeof(log));
    }
}

void vd_Sim_Task_Init(void)
{
    (void)memset(&s_sim, 0, sizeof(s_sim));
    vd_SimLap_Init(&s_sim.lap);
    vd_LogDecim_Init(&s_log_adc, (uint16_t)LOG_DIVIDER_ADC);
    vd_LogDecim_Init(&s_log_gps, (uint16_t)LOG_DIVIDER_GPS);
    vd_LogDecim_Init(&s_log_bms, (uint16_t)LOG_DIVIDER_BMS);
    s_sim.ui32_last_ms = osKernelGetTickCount();
    AMS_LOG_ERROR("[SIM] SIMULATED DATA: ADC, GPS, BMS and CAN are invented (FEATURE_SIM_DATA_ENABLE 1)\r\n");
}

void vd_Sim_Task_Step(uint32_t ui32_now_ms)
{
    const uint32_t ui32_dt_ms = ui32_now_ms - s_sim.ui32_last_ms;
    s_sim.ui32_last_ms = ui32_now_ms;
    vd_SimLap_Step(&s_sim.lap, ui32_dt_ms);

    prv_publish_can();
    if ((s_sim.ui32_cycles % SIM_GPS_EVERY_N) == 0u) {
        prv_publish_gps(ui32_now_ms);
    }
    if ((s_sim.ui32_cycles % SIM_ADC_EVERY_N) == 0u) {
        prv_publish_adc();
    }
    if ((s_sim.ui32_cycles % SIM_BMS_EVERY_N) == 0u) {
        prv_publish_bms();
    }
    s_sim.ui32_cycles++;
}

void vd_Sim_Manager_TaskProcess(void)
{
    uint32_t ui32_wake_ms = osKernelGetTickCount();
    for (;;) {
        vd_Sim_Task_Step(osKernelGetTickCount());
        ui32_wake_ms += SIM_TASK_PERIOD_MS;
        (void)osDelayUntil(ui32_wake_ms);   /* fixed rate, like the real periodic producers */
    }
}

AMS_Sim_State_t Sim_GetState(void)
{
    return s_sim;
}
