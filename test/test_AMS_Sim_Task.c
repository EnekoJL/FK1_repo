/**
 * @file    test_AMS_Sim_Task.c
 * @brief   Unit tests for Middleware/AMS_Sim_Task.c (bench simulation task).
 *          Mocks the Broker, the logger, the CAN task queue and CMSIS-RTOS;
 *          the session model, frame builders, payloads and decimators are real.
 */

#include <string.h>
#include "unity.h"
#include "mock_AMS_DataBroker.h"
#include "mock_AMS_Logger_Task.h"
#include "mock_AMS_CAN_Task.h"
#include "mock_cmsis_os.h"
#include "Middleware/AMS_Sim_Task.h"
#include "AMS_LogConfig.h"
#include "AMS_CanConfig.h"

TEST_SOURCE_FILE("Middleware/AMS_Sim_Task.c")
TEST_SOURCE_FILE("Algorithms/AMS_sim_lap.c")
TEST_SOURCE_FILE("Algorithms/AMS_sim_can.c")
TEST_SOURCE_FILE("Algorithms/AMS_sensors.c")
TEST_SOURCE_FILE("Algorithms/AMS_cell_stats.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_payloads.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_decimator.c")

static int  s_adc, s_vehicle, s_gps, s_bms, s_log_adc, s_log_gps, s_log_bms;
static int  s_tpdo[4], s_ivt_i, s_ivt_t, s_ivt_as;
static bool s_queue_ok;
static uint8_t s_last_ivt_counter;
static GPS_Data_t s_last_gps;
static AMS_BMS_Data_t s_last_bms;
static AMS_ADC_Data_t s_last_adc;

static bool prv_get_adc(AMS_ADC_Data_t *p, int n)
{
    (void)n;
    (void)memset(p, 0, sizeof(*p));
    p->i16_coolant_inlet_cC = -27315;   /* Broker init value: must survive */
    return true;
}
static bool prv_adc(const AMS_ADC_Data_t *p, int n) { (void)n; s_last_adc = *p; s_adc++; return true; }
static bool prv_vehicle(const Vehicle_Data_t *p, int n) { (void)p; (void)n; s_vehicle++; return true; }
static bool prv_gps(const GPS_Data_t *p, int n) { (void)n; s_last_gps = *p; s_gps++; return true; }
static bool prv_bms(const AMS_BMS_Data_t *p, int n) { (void)n; s_last_bms = *p; s_bms++; return true; }
static bool prv_log(uint8_t ui8_src, const void *p, uint8_t ui8_len, int n)
{
    (void)p; (void)n;
    if (ui8_src == (uint8_t)LOG_SRC_GPS_RMC) {
        TEST_ASSERT_EQUAL_UINT8(sizeof(LogPayloadGps_t), ui8_len);
        s_log_gps++;
    } else if (ui8_src == (uint8_t)LOG_SRC_BMS_SPI) {
        TEST_ASSERT_EQUAL_UINT8(sizeof(LogPayloadBms_t), ui8_len);
        s_log_bms++;
    } else if (ui8_src == (uint8_t)LOG_SRC_SENSORS_ADC) {
        TEST_ASSERT_EQUAL_UINT8(sizeof(LogPayloadAdc_t), ui8_len);
        s_log_adc++;
    } else {
        TEST_FAIL_MESSAGE("unexpected log record (CAN frames are logged by the CAN task)");
    }
    return true;
}
static bool prv_post(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc, int n)
{
    (void)n;
    switch (ui32_id) {
        case CAN_ID_SEVCON_TPDO1: s_tpdo[0]++; TEST_ASSERT_EQUAL_UINT8(8u, ui8_dlc); break;
        case CAN_ID_SEVCON_TPDO2: s_tpdo[1]++; TEST_ASSERT_EQUAL_UINT8(8u, ui8_dlc); break;
        case CAN_ID_SEVCON_TPDO3: s_tpdo[2]++; TEST_ASSERT_EQUAL_UINT8(8u, ui8_dlc); break;
        case CAN_ID_SEVCON_TPDO4: s_tpdo[3]++; TEST_ASSERT_EQUAL_UINT8(7u, ui8_dlc); break;   /* Gen4: 7 bytes */
        case CAN_ID_IVT_RESULT_I:
            s_ivt_i++;
            TEST_ASSERT_EQUAL_UINT8(6u, ui8_dlc);
            TEST_ASSERT_EQUAL_HEX8(CAN_IVT_MUX_CURRENT, p_data[0]);
            s_last_ivt_counter = (uint8_t)(p_data[1] & 0x0Fu);
            break;
        case CAN_ID_IVT_RESULT_T:  s_ivt_t++;  TEST_ASSERT_EQUAL_HEX8(CAN_IVT_MUX_TEMPERATURE, p_data[0]); break;
        case CAN_ID_IVT_RESULT_AS: s_ivt_as++; TEST_ASSERT_EQUAL_HEX8(CAN_IVT_MUX_CHARGE, p_data[0]); break;
        default: TEST_FAIL_MESSAGE("unexpected CAN ID");
    }
    return s_queue_ok;
}

void setUp(void)
{
    s_adc = s_vehicle = s_gps = s_bms = s_log_adc = s_log_gps = s_log_bms = 0;
    (void)memset(s_tpdo, 0, sizeof(s_tpdo));
    s_ivt_i = s_ivt_t = s_ivt_as = 0;
    s_queue_ok = true;
    b_Broker_Get_ADCData_Stub(prv_get_adc);
    b_Broker_Update_ADCData_Stub(prv_adc);
    b_Broker_Update_VehicleState_Stub(prv_vehicle);
    b_Broker_Update_GPSData_Stub(prv_gps);
    b_Broker_Update_BMSData_Stub(prv_bms);
    b_Logger_WriteEvent_Stub(prv_log);
    b_CAN_RxQueue_Post_Stub(prv_post);
    osKernelGetTickCount_ExpectAndReturn(1000u);
    vd_Sim_Task_Init();
}
void tearDown(void) {}

static void prv_run_cycles(uint32_t ui32_cycles)
{
    uint32_t ui32_now = 1000u;
    for (uint32_t ui32_i = 0u; ui32_i < ui32_cycles; ui32_i++) {
        ui32_now += SIM_TASK_PERIOD_MS;
        vd_Sim_Task_Step(ui32_now);
    }
}

void test_Rates_match_the_real_producers(void)
{
    prv_run_cycles(100u);   /* 1 s */
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_EQUAL_INT(50, s_tpdo[i]);   /* 50 Hz each, like the Sevcon */
    }
    TEST_ASSERT_EQUAL_INT(50, s_ivt_i);
    TEST_ASSERT_EQUAL_INT(10, s_ivt_as);
    TEST_ASSERT_EQUAL_INT(1, s_ivt_t);
    TEST_ASSERT_EQUAL_INT(10, s_gps);
    TEST_ASSERT_EQUAL_INT(4, s_adc);
    TEST_ASSERT_EQUAL_INT(4, s_vehicle);
    TEST_ASSERT_EQUAL_INT((int)(1000u / BMS_TASK_PERIOD_MS), s_bms);   /* 10 Hz */
    TEST_ASSERT_EQUAL_UINT32(100u, Sim_GetState().ui32_cycles);
    TEST_ASSERT_EQUAL_UINT32(1000u, Sim_GetState().lap.ui32_time_ms);
    TEST_ASSERT_EQUAL_UINT32(261u, Sim_GetState().ui32_can_frames);   /* 50 x 5 + 10 As + 1 T */
}

void test_Sd_records_follow_the_log_config_rates(void)
{
    prv_run_cycles(100u);   /* 1 s */
    TEST_ASSERT_EQUAL_INT((int)(10u / LOG_DIVIDER_GPS), s_log_gps);
    TEST_ASSERT_EQUAL_INT((int)LOG_RATE_ADC_HZ, s_log_adc);
    TEST_ASSERT_EQUAL_INT((int)LOG_RATE_BMS_HZ, s_log_bms);
}

void test_Ivt_counter_advances_by_one_per_frame(void)
{
    prv_run_cycles(2u * 20u);   /* 20 current frames: the 4-bit counter wraps once */
    TEST_ASSERT_EQUAL_INT(20, s_ivt_i);
    TEST_ASSERT_EQUAL_UINT8(19u & 0x0Fu, s_last_ivt_counter);
}

void test_Full_can_queue_is_counted_not_fatal(void)
{
    s_queue_ok = false;
    prv_run_cycles(2u);
    TEST_ASSERT_EQUAL_UINT32(0u, Sim_GetState().ui32_can_frames);
    TEST_ASSERT_EQUAL_UINT32(7u, Sim_GetState().ui32_can_drops);   /* 4 TPDO + I + As + T at cycle 0 */
}

void test_Gps_bms_and_adc_snapshots_are_complete(void)
{
    prv_run_cycles(26u);
    TEST_ASSERT_TRUE(s_last_gps.b_fix_valid);
    TEST_ASSERT_EQUAL_UINT16(2026u, s_last_gps.ui16_year);
    TEST_ASSERT_TRUE(s_last_bms.ui32_pack_voltage_mV > 28u * 3500u);
    TEST_ASSERT_EQUAL_HEX32(0u, s_last_bms.ui32_fault_flags);
    TEST_ASSERT_EQUAL_INT16(-27315, s_last_adc.i16_coolant_inlet_cC);   /* untouched Broker field */
    TEST_ASSERT_TRUE(s_last_adc.ui32_voltage_adc1_mV > 2000u);          /* 12 V divider output */
}

void test_Init_restarts_the_session(void)
{
    prv_run_cycles(100u);
    osKernelGetTickCount_ExpectAndReturn(5000u);
    vd_Sim_Task_Init();
    TEST_ASSERT_EQUAL_UINT32(0u, Sim_GetState().ui32_cycles);
    TEST_ASSERT_EQUAL_UINT32(0u, Sim_GetState().lap.ui32_time_ms);
    TEST_ASSERT_EQUAL_UINT32(5000u, Sim_GetState().ui32_last_ms);
    TEST_ASSERT_EQUAL_UINT32(0u, Sim_GetState().ui32_can_frames);
}
