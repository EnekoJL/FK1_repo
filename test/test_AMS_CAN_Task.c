/**
 * @file    test_AMS_CAN_Task.c
 * @brief   Unit tests for Middleware/AMS_CAN_Task.c.
 *
 *          Mocks CMSIS-RTOS, HAL CAN / Error_Handler (main.h), AMS_can_driver.h,
 *          AMS_DataBroker.h and AMS_Logger_Task.h; links the real router,
 *          Sevcon and IVT-S parsers and the SD payload builders.
 *
 *          The RX queue is file-static and created once: the first two tests
 *          run before it exists (Unity runs tests in file order), the rest
 *          share it.
 */

#include "unity.h"
#include "mock_cmsis_os.h"
#include "mock_main.h"
#include "mock_AMS_can_driver.h"
#include "mock_AMS_DataBroker.h"
#include "mock_AMS_Logger_Task.h"
#include "Algorithms/AMS_log_format.h"
#include "Middleware/AMS_CAN_Task.h"
#include "AMS_CanConfig.h"
#include <string.h>

TEST_SOURCE_FILE("Middleware/AMS_CAN_Task.c")
TEST_SOURCE_FILE("Algorithms/AMS_can_router.c")
TEST_SOURCE_FILE("Algorithms/AMS_sevcon_parser.c")
TEST_SOURCE_FILE("Algorithms/AMS_ivt_parser.c")
TEST_SOURCE_FILE("Algorithms/AMS_log_payloads.c")

#define FAKE_CAN_QUEUE ((osMessageQueueId_t)0x2001)

/* Same layout as CAN_RxPacket_t in AMS_CAN_Task.c (private there). */
typedef struct {
    uint32_t ui32_id;
    uint8_t  ui8_dlc;
    uint8_t  aui8_data[8];
} QueuedPkt_t;

static CAN_HandleTypeDef s_fake_hcan;
static bool              s_b_queue_created;

/* --- fake queue / Broker --- */
static osStatus_t            s_e_put_status;
static int                   s_i32_put_calls;
static QueuedPkt_t           s_last_put;
static osStatus_t            s_e_get_status;
static QueuedPkt_t           s_next_get;
static bool                  s_b_broker_ok;
static int                   s_i32_broker_calls;
static AMS_Powertrain_Data_t s_broker_captured;
static int                    s_i32_current_calls;
static AMS_PackCurrent_Data_t s_current_captured;

/* --- fake SD logger --- */
static int             s_i32_log_calls;
static uint8_t         s_ui8_last_log_src;
static LogPayloadCan_t s_last_log;

static bool prv_logger_stub(uint8_t ui8_src, const void *p_payload, uint8_t ui8_len, int num_calls)
{
    (void)num_calls;
    TEST_ASSERT_EQUAL_UINT8(sizeof(LogPayloadCan_t), ui8_len);
    s_i32_log_calls++;
    s_ui8_last_log_src = ui8_src;
    (void)memcpy(&s_last_log, p_payload, sizeof(s_last_log));
    return true;
}

static osStatus_t prv_queue_put_stub(osMessageQueueId_t mq, const void *msg_ptr,
                                     uint8_t msg_prio, uint32_t timeout, int num_calls)
{
    (void)mq; (void)msg_prio; (void)timeout; (void)num_calls;
    TEST_ASSERT_EQUAL_UINT32(0U, timeout);   /* ISR: never block */
    s_i32_put_calls++;
    (void)memcpy(&s_last_put, msg_ptr, sizeof(s_last_put));
    return s_e_put_status;
}

static osStatus_t prv_queue_get_stub(osMessageQueueId_t mq, void *msg_ptr,
                                     uint8_t *msg_prio, uint32_t timeout, int num_calls)
{
    (void)mq; (void)msg_prio; (void)timeout; (void)num_calls;
    if (s_e_get_status == osOK) {
        (void)memcpy(msg_ptr, &s_next_get, sizeof(s_next_get));
    }
    return s_e_get_status;
}

static bool prv_broker_update_stub(const AMS_Powertrain_Data_t *p_new, int num_calls)
{
    (void)num_calls;
    s_i32_broker_calls++;
    s_broker_captured = *p_new;
    return s_b_broker_ok;
}

static bool prv_broker_current_stub(const AMS_PackCurrent_Data_t *p_new, int num_calls)
{
    (void)num_calls;
    s_i32_current_calls++;
    s_current_captured = *p_new;
    return s_b_broker_ok;
}

/* Filters in bank order; ui32_failing_bank returns false (0 = none). */
static void prv_expect_filters(uint32_t ui32_failing_bank)
{
    static const uint32_t aui32_ids[7]   = {0x181U, 0x281U, 0x381U, 0x481U, 0x521U, 0x525U, 0x527U};
    static const uint32_t aui32_banks[7] = {14U, 15U, 16U, 17U, 18U, 19U, 20U};
    for (int i = 0; i < 7; i++) {
        b_AMS_CAN_ConfigureFilter_ExpectAndReturn(aui32_ids[i], 0x7FFU, aui32_banks[i],
                                                  aui32_banks[i] != ui32_failing_bank);
    }
}

static void prv_expect_queue(void)
{
    if (!s_b_queue_created) {
        osMessageQueueNew_ExpectAndReturn(16U, sizeof(QueuedPkt_t), NULL, FAKE_CAN_QUEUE);
        s_b_queue_created = true;
    }
}

static void prv_init_ok(void)
{
    prv_expect_queue();
    vd_AMS_CAN_Init_Expect(&s_fake_hcan);
    prv_expect_filters(0U);
    b_AMS_CAN_Start_ExpectAndReturn(true);
    vd_CAN_Task_Init(&s_fake_hcan);
}

static void prv_queue_frame(uint32_t ui32_id, uint8_t ui8_dlc, const uint8_t *p_data)
{
    (void)memset(&s_next_get, 0, sizeof(s_next_get));
    s_next_get.ui32_id = ui32_id;
    s_next_get.ui8_dlc = ui8_dlc;
    if (p_data != NULL) {
        (void)memcpy(s_next_get.aui8_data, p_data, 8U);
    }
}

void setUp(void)
{
    s_e_put_status = osOK;
    s_i32_put_calls = 0;
    (void)memset(&s_last_put, 0, sizeof(s_last_put));
    s_e_get_status = osOK;
    (void)memset(&s_next_get, 0, sizeof(s_next_get));
    s_b_broker_ok = true;
    s_i32_broker_calls = 0;
    (void)memset(&s_broker_captured, 0, sizeof(s_broker_captured));

    osMessageQueuePut_Stub(prv_queue_put_stub);
    osMessageQueueGet_Stub(prv_queue_get_stub);
    b_Broker_Update_PowertrainData_Stub(prv_broker_update_stub);
    s_i32_current_calls = 0;
    (void)memset(&s_current_captured, 0, sizeof(s_current_captured));
    b_Broker_Update_PackCurrentData_Stub(prv_broker_current_stub);
    s_i32_log_calls = 0;
    s_ui8_last_log_src = 0U;
    (void)memset(&s_last_log, 0, sizeof(s_last_log));
    b_Logger_WriteEvent_Stub(prv_logger_stub);
}

void tearDown(void) {}

/* =========================================================================
 * Before the queue exists (MUST stay first)
 * ========================================================================= */

void test_T00_before_init_step_and_isr_post_do_nothing(void)
{
    CAN_RxHeaderTypeDef hdr = { .StdId = 0x181U, .IDE = CAN_ID_STD, .RTR = CAN_RTR_DATA, .DLC = 8U };
    uint8_t aui8_data[8] = {0};

    vd_CAN_RxQueue_PostFromISR(&hdr, aui8_data);
    TEST_ASSERT_FALSE(b_CAN_RxQueue_Post(0x181U, aui8_data, 8U));
    TEST_ASSERT_EQUAL_INT(0, s_i32_put_calls);
    TEST_ASSERT_FALSE(b_CAN_Task_Step(0U));
}

void test_T01_queue_creation_failure_stops_before_the_bus(void)
{
    osMessageQueueNew_ExpectAndReturn(16U, sizeof(QueuedPkt_t), NULL, NULL);
    Error_Handler_Expect();   /* no driver bind, no filter, no start after it */

    vd_CAN_Task_Init(&s_fake_hcan);
    TEST_ASSERT_FALSE(b_CAN_Task_Step(0U));
}

/* =========================================================================
 * vd_CAN_Task_Init(): queue once, 7 filters (banks 14..20), start
 * ========================================================================= */

void test_Init_configures_the_bus_map_and_starts(void)
{
    prv_init_ok();
    const CAN_RxStats_t stats = CAN_GetRxStats();
    TEST_ASSERT_EQUAL_UINT32(0U, stats.ui32_queue_drops);
    TEST_ASSERT_EQUAL_UINT32(0U, stats.ui32_unknown_id);
}

void test_Init_again_reuses_the_queue(void)
{
    prv_init_ok();   /* first call already created it: no osMessageQueueNew expected */
    prv_init_ok();
}

void test_Init_start_failure_calls_Error_Handler(void)
{
    prv_expect_queue();
    vd_AMS_CAN_Init_Expect(&s_fake_hcan);
    prv_expect_filters(0U);
    b_AMS_CAN_Start_ExpectAndReturn(false);
    Error_Handler_Expect();
    vd_CAN_Task_Init(&s_fake_hcan);
}

void test_Init_any_filter_failure_calls_Error_Handler_after_trying_all(void)
{
    prv_expect_queue();
    vd_AMS_CAN_Init_Expect(&s_fake_hcan);
    prv_expect_filters(16U);   /* TPDO3 bank fails; the other six are still configured */
    Error_Handler_Expect();
    vd_CAN_Task_Init(&s_fake_hcan);
}

/* =========================================================================
 * vd_CAN_RxQueue_PostFromISR()
 * ========================================================================= */

void test_Isr_posts_std_and_ext_ids_and_counts_drops(void)
{
    prv_init_ok();
    uint8_t aui8_data[8] = {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U};

    CAN_RxHeaderTypeDef hdr_std = { .StdId = 0x281U, .IDE = CAN_ID_STD, .RTR = CAN_RTR_DATA, .DLC = 8U };
    vd_CAN_RxQueue_PostFromISR(&hdr_std, aui8_data);
    TEST_ASSERT_EQUAL_INT(1, s_i32_put_calls);
    TEST_ASSERT_EQUAL_UINT32(0x281U, s_last_put.ui32_id);
    TEST_ASSERT_EQUAL_UINT8(8U, s_last_put.ui8_dlc);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(aui8_data, s_last_put.aui8_data, 8);

    CAN_RxHeaderTypeDef hdr_ext = { .ExtId = 0x18FEF100U, .IDE = CAN_ID_EXT, .RTR = CAN_RTR_DATA, .DLC = 6U };
    vd_CAN_RxQueue_PostFromISR(&hdr_ext, aui8_data);
    TEST_ASSERT_EQUAL_UINT32(0x18FEF100U, s_last_put.ui32_id);
    TEST_ASSERT_EQUAL_UINT8(6U, s_last_put.ui8_dlc);

    s_e_put_status = osErrorResource;
    vd_CAN_RxQueue_PostFromISR(&hdr_std, aui8_data);
    TEST_ASSERT_EQUAL_UINT32(1U, CAN_GetRxStats().ui32_queue_drops);
}

void test_Isr_ignores_remote_frames_and_null_arguments(void)
{
    prv_init_ok();
    uint8_t aui8_data[8] = {0};
    CAN_RxHeaderTypeDef hdr_rtr = { .StdId = 0x181U, .IDE = CAN_ID_STD, .RTR = CAN_RTR_REMOTE, .DLC = 8U };

    vd_CAN_RxQueue_PostFromISR(&hdr_rtr, aui8_data);
    vd_CAN_RxQueue_PostFromISR(NULL, aui8_data);
    vd_CAN_RxQueue_PostFromISR(&hdr_rtr, NULL);
    TEST_ASSERT_EQUAL_INT(0, s_i32_put_calls);
}

void test_Isr_clamps_a_dlc_above_8(void)
{
    prv_init_ok();
    uint8_t aui8_data[8] = {0};
    CAN_RxHeaderTypeDef hdr = { .StdId = 0x181U, .IDE = CAN_ID_STD, .RTR = CAN_RTR_DATA, .DLC = 15U };

    vd_CAN_RxQueue_PostFromISR(&hdr, aui8_data);
    TEST_ASSERT_EQUAL_UINT8(8U, s_last_put.ui8_dlc);
}

/* =========================================================================
 * b_CAN_Task_Step(): route, decode, publish, count
 * ========================================================================= */

void test_Step_accumulates_tpdos_and_publishes_to_the_broker(void)
{
    prv_init_ok();

    /* TPDO2: 6000 RPM, actual torque 400 x 0.0625 Nm = 25000 mNm */
    const uint8_t aui8_tpdo2[8] = {0x70U, 0x17U, 0x00U, 0x00U, 0x00U, 0x00U, 0x90U, 0x01U};
    prv_queue_frame(0x281U, 8U, aui8_tpdo2);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(1, s_i32_broker_calls);
    TEST_ASSERT_EQUAL_INT32(6000, s_broker_captured.i32_inverter_rpm);
    TEST_ASSERT_EQUAL_INT32(25000, s_broker_captured.i32_actual_torque_mNm);
    TEST_ASSERT_EQUAL_HEX8(CAN_SEVCON_SEEN_TPDO2, s_broker_captured.ui8_tpdo_seen_mask);

    /* TPDO3: 1600 x 0.0625 V = 100 V; RPM from TPDO2 stays */
    const uint8_t aui8_tpdo3[8] = {0x40U, 0x06U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    prv_queue_frame(0x381U, 8U, aui8_tpdo3);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(2, s_i32_broker_calls);
    TEST_ASSERT_EQUAL_INT32(6000, s_broker_captured.i32_inverter_rpm);
    TEST_ASSERT_EQUAL_UINT32(100000U, s_broker_captured.ui32_battery_voltage_mV);
    TEST_ASSERT_EQUAL_HEX8(CAN_SEVCON_SEEN_TPDO2 | CAN_SEVCON_SEEN_TPDO3, s_broker_captured.ui8_tpdo_seen_mask);
    TEST_ASSERT_EQUAL_UINT32(2U, CAN_GetRxStats().ui32_sevcon_pdo);
}

void test_Step_counts_unknown_and_short_frames_separately_without_publishing(void)
{
    prv_init_ok();

    prv_queue_frame(0x580U, 8U, NULL);   /* no SDO on the bus: unknown */
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    prv_queue_frame(0x7FFU, 8U, NULL);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    prv_queue_frame(0x181U, 4U, NULL);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));

    const CAN_RxStats_t stats = CAN_GetRxStats();
    TEST_ASSERT_EQUAL_UINT32(2U, stats.ui32_unknown_id);
    TEST_ASSERT_EQUAL_UINT32(1U, stats.ui32_bad_dlc);
    TEST_ASSERT_EQUAL_UINT32(0U, stats.ui32_sevcon_pdo);
    TEST_ASSERT_EQUAL_INT(0, s_i32_broker_calls);
}

void test_Step_counts_every_broker_failure_and_recovers(void)
{
    prv_init_ok();
    s_b_broker_ok = false;
    prv_queue_frame(0x181U, 8U, NULL);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));   /* second failure: counted, not printed again */
    TEST_ASSERT_EQUAL_UINT32(2U, CAN_GetRxStats().ui32_broker_fails);

    s_b_broker_ok = true;
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_UINT32(2U, CAN_GetRxStats().ui32_broker_fails);
    TEST_ASSERT_EQUAL_INT(3, s_i32_broker_calls);
}

void test_Step_returns_false_on_queue_timeout(void)
{
    prv_init_ok();
    s_e_get_status = osErrorTimeout;
    TEST_ASSERT_FALSE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(0, s_i32_broker_calls);
}

/* =========================================================================
 * IVT-S results (0x521 I, 0x525 T, 0x527 As): decode, publish pack_current
 * on the current frame only, count
 * ========================================================================= */

void test_Step_ivt_current_frames_publish_the_pack_current(void)
{
    prv_init_ok();

    /* counter 4, state 0, 0x0001E240 = 123456 mA (big endian) */
    const uint8_t aui8_f1[8] = {0x00U, 0x04U, 0x00U, 0x01U, 0xE2U, 0x40U, 0x00U, 0x00U};
    prv_queue_frame(0x521U, 6U, aui8_f1);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(1, s_i32_current_calls);
    TEST_ASSERT_EQUAL_INT32(123456, s_current_captured.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_UINT32(1U, s_current_captured.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT32(0U, s_current_captured.ui32_frames_lost);

    /* counter 7 (5 and 6 lost), state OCS, -100 mA */
    const uint8_t aui8_f2[8] = {0x00U, 0x17U, 0xFFU, 0xFFU, 0xFFU, 0x9CU, 0x00U, 0x00U};
    prv_queue_frame(0x521U, 6U, aui8_f2);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT32(-100, s_current_captured.i32_pack_current_mA);
    TEST_ASSERT_TRUE(s_current_captured.b_overcurrent);
    TEST_ASSERT_EQUAL_UINT32(2U, s_current_captured.ui32_frames_rx);
    TEST_ASSERT_EQUAL_UINT32(2U, s_current_captured.ui32_frames_lost);

    TEST_ASSERT_EQUAL_UINT32(2U, CAN_GetRxStats().ui32_ivt_results);
    TEST_ASSERT_EQUAL_INT(0, s_i32_broker_calls);   /* powertrain untouched */
}

void test_Step_ivt_wrong_mux_and_short_frame_are_counted_not_published(void)
{
    prv_init_ok();

    const uint8_t aui8_u1[8] = {0x01U, 0x05U, 0x00U, 0x00U, 0x88U, 0xB8U, 0x00U, 0x00U};
    prv_queue_frame(0x521U, 6U, aui8_u1);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    prv_queue_frame(0x521U, 5U, aui8_u1);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));

    const CAN_RxStats_t stats = CAN_GetRxStats();
    TEST_ASSERT_EQUAL_UINT32(1U, stats.ui32_bad_content);
    TEST_ASSERT_EQUAL_UINT32(1U, stats.ui32_bad_dlc);
    TEST_ASSERT_EQUAL_UINT32(0U, stats.ui32_ivt_results);
    TEST_ASSERT_EQUAL_INT(0, s_i32_current_calls);
}

void test_Init_resets_the_ivt_state(void)
{
    prv_init_ok();
    const uint8_t aui8_f[8] = {0x00U, 0x09U, 0x00U, 0x00U, 0x00U, 0x01U, 0x00U, 0x00U};
    prv_queue_frame(0x521U, 6U, aui8_f);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));

    prv_init_ok();
    const uint8_t aui8_g[8] = {0x00U, 0x02U, 0x00U, 0x00U, 0x00U, 0x02U, 0x00U, 0x00U};
    prv_queue_frame(0x521U, 6U, aui8_g);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_UINT32(1U, s_current_captured.ui32_frames_rx);   /* counting restarted */
    TEST_ASSERT_EQUAL_UINT32(0U, s_current_captured.ui32_frames_lost);
}

void test_Step_ivt_temperature_and_charge_ride_along_with_the_next_current_frame(void)
{
    prv_init_ok();

    const uint8_t aui8_t[8]  = {0x04U, 0x00U, 0x00U, 0x00U, 0x00U, 0xFBU, 0x00U, 0x00U};  /* 25.1 degC */
    const uint8_t aui8_as[8] = {0x06U, 0x00U, 0x00U, 0x00U, 0x0EU, 0x10U, 0x00U, 0x00U};  /* 3600 As */
    const uint8_t aui8_i[8]  = {0x00U, 0x00U, 0x00U, 0x00U, 0x03U, 0xE8U, 0x00U, 0x00U};  /* 1000 mA */
    prv_queue_frame(0x525U, 6U, aui8_t);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    prv_queue_frame(0x527U, 6U, aui8_as);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(0, s_i32_current_calls);   /* freshness follows the current only */

    prv_queue_frame(0x521U, 6U, aui8_i);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(1, s_i32_current_calls);
    TEST_ASSERT_EQUAL_INT16(2510, s_current_captured.i16_sensor_temp_cC);
    TEST_ASSERT_EQUAL_INT32(3600, s_current_captured.i32_charge_As);
    TEST_ASSERT_EQUAL_INT32(1000, s_current_captured.i32_pack_current_mA);
    TEST_ASSERT_EQUAL_HEX8(CAN_IVT_SEEN_CURRENT | CAN_IVT_SEEN_TEMPERATURE | CAN_IVT_SEEN_CHARGE,
                           s_current_captured.ui8_results_seen_mask);
    TEST_ASSERT_EQUAL_UINT32(3U, CAN_GetRxStats().ui32_ivt_results);
}

void test_Errors_fifo0_overrun_is_counted_once_per_call(void)
{
    prv_init_ok();

    vd_CAN_CountErrorsFromISR(HAL_CAN_ERROR_RX_FOV0);
    vd_CAN_CountErrorsFromISR(HAL_CAN_ERROR_RX_FOV0 | 0x00000001U);   /* + another HAL bit */
    TEST_ASSERT_EQUAL_UINT32(2U, CAN_GetRxStats().ui32_fifo0_overruns);
    TEST_ASSERT_EQUAL_UINT32(0U, CAN_GetRxStats().ui32_queue_drops);  /* separate counter */
}

void test_Errors_without_the_overrun_bit_are_ignored(void)
{
    prv_init_ok();

    vd_CAN_CountErrorsFromISR(0U);
    vd_CAN_CountErrorsFromISR(~HAL_CAN_ERROR_RX_FOV0);   /* every other bit */
    TEST_ASSERT_EQUAL_UINT32(0U, CAN_GetRxStats().ui32_fifo0_overruns);
}

void test_Init_resets_the_overrun_counter(void)
{
    prv_init_ok();
    vd_CAN_CountErrorsFromISR(HAL_CAN_ERROR_RX_FOV0);
    TEST_ASSERT_EQUAL_UINT32(1U, CAN_GetRxStats().ui32_fifo0_overruns);

    prv_init_ok();
    TEST_ASSERT_EQUAL_UINT32(0U, CAN_GetRxStats().ui32_fifo0_overruns);
}

/* =========================================================================
 * SD log: every received frame, raw (LOG_SRC_CAN_INVERTER)
 * ========================================================================= */

void test_Step_logs_every_frame_raw_known_or_not(void)
{
    const uint8_t aui8_data[8] = { 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U };
    prv_init_ok();

    prv_queue_frame(0x281U, 8U, aui8_data);
    TEST_ASSERT_TRUE(b_CAN_Task_Step(0U));
    TEST_ASSERT_EQUAL_INT(1, s_i32_log_calls);
    TEST_ASSERT_EQUAL_UINT8(LOG_SRC_CAN_INVERTER, s_ui8_last_log_src);
    TEST_ASSERT_EQUAL_HEX16(0x281U, s_last_log.ui16_can_id);
    TEST_ASSERT_EQUAL_UINT8(8U, s_last_log.ui8_dlc);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_data, s_last_log.aui8_data, 8U);

    prv_queue_frame(0x7FFU, 3U, aui8_data);   /* unknown ID, short: still logged as received */
    TEST_ASSERT_TRUE(b_CAN_Task_Step(0U));
    TEST_ASSERT_EQUAL_INT(2, s_i32_log_calls);
    TEST_ASSERT_EQUAL_HEX16(0x7FFU, s_last_log.ui16_can_id);
    TEST_ASSERT_EQUAL_UINT8(3U, s_last_log.ui8_dlc);
}

void test_Step_queue_timeout_logs_nothing(void)
{
    prv_init_ok();
    s_e_get_status = osErrorTimeout;
    TEST_ASSERT_FALSE(b_CAN_Task_Step(10U));
    TEST_ASSERT_EQUAL_INT(0, s_i32_log_calls);
}

/* =========================================================================
 * Bench simulation: no CAN2, frames posted from a task
 * ========================================================================= */

/* No HAL / driver expectation: any call to them fails the test. */
void test_InitNoBus_resets_without_touching_can2(void)
{
    vd_CAN_Task_InitNoBus();   /* the queue exists from the tests above: not created again */
    const CAN_RxStats_t stats = CAN_GetRxStats();
    TEST_ASSERT_EQUAL_UINT32(0U, stats.ui32_sevcon_pdo);
}

void test_Task_post_queues_the_frame_and_counts_a_full_queue(void)
{
    const uint8_t aui8_data[8] = { 0x11U, 0x22U, 0x33U, 0x44U, 0x55U, 0x66U, 0x77U, 0x88U };
    vd_CAN_Task_InitNoBus();

    TEST_ASSERT_TRUE(b_CAN_RxQueue_Post(0x521U, aui8_data, 6U));
    TEST_ASSERT_EQUAL_INT(1, s_i32_put_calls);
    TEST_ASSERT_EQUAL_UINT32(0x521U, s_last_put.ui32_id);
    TEST_ASSERT_EQUAL_UINT8(6U, s_last_put.ui8_dlc);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(aui8_data, s_last_put.aui8_data, 6U);
    TEST_ASSERT_EQUAL_HEX8(0U, s_last_put.aui8_data[6]);   /* bytes after DLC are 0 */

    TEST_ASSERT_TRUE(b_CAN_RxQueue_Post(0x181U, aui8_data, 12U));   /* DLC clamped */
    TEST_ASSERT_EQUAL_UINT8(8U, s_last_put.ui8_dlc);

    s_e_put_status = osErrorResource;
    TEST_ASSERT_FALSE(b_CAN_RxQueue_Post(0x181U, aui8_data, 8U));
    TEST_ASSERT_EQUAL_UINT32(1U, CAN_GetRxStats().ui32_queue_drops);
    TEST_ASSERT_FALSE(b_CAN_RxQueue_Post(0x181U, NULL, 8U));
}
