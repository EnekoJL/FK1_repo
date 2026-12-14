/**
 * @file    test_AMS_gps_driver.c
 * @brief   Unit tests for Drivers_Custom/AMS_gps_driver.c — specifically the
 *          DMA-vs-IT reception fallback added when USART3 (bench-test UART,
 *          no DMA stream wired) needed to work alongside USART6 (production,
 *          DMA-wired). See the file header of AMS_gps_driver.c for the full
 *          story; this test locks in the exact branch this session's fix
 *          depends on: HAL_UARTEx_ReceiveToIdle_DMA() when hdmarx != NULL,
 *          HAL_UARTEx_ReceiveToIdle_IT() when hdmarx == NULL — and never
 *          both for the same call.
 *
 *          Mocks main.h (CMock) for HAL_UARTEx_ReceiveToIdle_DMA/IT — see
 *          test/vendor_stubs/main.h for the UART_HandleTypeDef/
 *          DMA_HandleTypeDef stub shapes.
 *
 *          ORDER MATTERS: s_phuart is a file-scope static in
 *          AMS_gps_driver.c that persists for the whole test binary's run
 *          (Unity does not restart the process between tests), same as
 *          test_AMS_DataBroker.c. The "before
 *          Init()" test MUST run first, before anything else calls
 *          vd_AMS_GPS_Init() and leaves s_phuart non-NULL for good.
 */

#include "unity.h"
#include "mock_main.h"
#include "Drivers_Custom/AMS_gps_driver.h"

TEST_SOURCE_FILE("Drivers_Custom/AMS_gps_driver.c")

/* USART3/USART6 in test/vendor_stubs/main.h point here. */
USART_TypeDef stub_USART3, stub_USART6;

/* Registered RX handler spy */
static const uint8_t *s_rx_data;
static uint16_t       s_rx_size;
static int            s_rx_calls;
static void spy_rx_handler(const uint8_t *p_data, uint16_t ui16_size)
{
    s_rx_data = p_data;
    s_rx_size = ui16_size;
    s_rx_calls++;
}

void setUp(void)
{
    s_rx_data = NULL;
    s_rx_size = 0u;
    s_rx_calls = 0;
}
void tearDown(void) {}

/* =========================================================================
 * T00 — StartReceive() before Init() (s_phuart still NULL) must do nothing
 * — no mock expected, fails if either reception function gets called.
 * MUST run first — see the file header note on s_phuart's lifetime.
 * ========================================================================= */

void test_T00_StartReceive_before_init_does_nothing(void)
{
    TEST_ASSERT_FALSE(b_AMS_GPS_StartReceive());
    TEST_ASSERT_FALSE(b_AMS_GPS_RestartReceive());
    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

/* =========================================================================
 * hdmarx != NULL (USART6 / production) -> DMA path armed, IT path untouched.
 * (CMock fails the test if HAL_UARTEx_ReceiveToIdle_IT is called without
 * being _Expect'd, so "IT untouched" is enforced implicitly.)
 * ========================================================================= */

void test_StartReceive_with_dma_wired_uses_dma_reception(void)
{
    DMA_HandleTypeDef dma;
    UART_HandleTypeDef huart = {0};
    huart.hdmarx = &dma;

    vd_AMS_GPS_Init(&huart);

    HAL_UARTEx_ReceiveToIdle_DMA_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_DMA_IgnoreArg_pData();

    TEST_ASSERT_TRUE(b_AMS_GPS_StartReceive());
    TEST_ASSERT_TRUE(b_AMS_GPS_IsReceiving());
}

/* =========================================================================
 * hdmarx == NULL (USART3 / bench test, no DMA stream wired) -> IT path
 * armed instead, without crashing on the NULL hdmarx.
 * ========================================================================= */

void test_StartReceive_without_dma_falls_back_to_interrupt_reception(void)
{
    UART_HandleTypeDef huart = {0};
    huart.hdmarx = NULL;

    vd_AMS_GPS_Init(&huart);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    TEST_ASSERT_TRUE(b_AMS_GPS_StartReceive());
    TEST_ASSERT_TRUE(b_AMS_GPS_IsReceiving());
}

/* =========================================================================
 * Init enables the UART IRQ in the NVIC (priority 5) for USART3 / USART6,
 * and nothing for any other instance.
 * ========================================================================= */

void test_Init_on_usart3_enables_its_irq(void)
{
    UART_HandleTypeDef huart = { .Instance = USART3 };

    HAL_NVIC_SetPriority_Expect(USART3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ_Expect(USART3_IRQn);

    vd_AMS_GPS_Init(&huart);
}

void test_Init_on_usart6_enables_its_irq(void)
{
    UART_HandleTypeDef huart = { .Instance = USART6 };

    HAL_NVIC_SetPriority_Expect(USART6_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ_Expect(USART6_IRQn);

    vd_AMS_GPS_Init(&huart);
}

void test_Init_on_other_uart_or_null_touches_no_irq(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    vd_AMS_GPS_Init(NULL);
}

/* =========================================================================
 * RX event on the bound UART: burst goes to the registered handler, then
 * reception is re-armed.
 * ========================================================================= */

void test_RxEvent_on_bound_uart_calls_handler_then_rearms(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    vd_AMS_GPS_RegisterRxHandler(spy_rx_handler);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    HAL_UARTEx_RxEventCallback(&huart, 42u);

    TEST_ASSERT_EQUAL_INT(1, s_rx_calls);
    TEST_ASSERT_EQUAL_UINT16(42u, s_rx_size);
    TEST_ASSERT_NOT_NULL(s_rx_data);
}

void test_RxEvent_without_handler_still_rearms(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    vd_AMS_GPS_RegisterRxHandler(NULL);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    HAL_UARTEx_RxEventCallback(&huart, 10u);
}

void test_RxEvent_on_other_uart_is_ignored(void)
{
    UART_HandleTypeDef bound = {0};
    UART_HandleTypeDef other = {0};
    vd_AMS_GPS_Init(&bound);
    vd_AMS_GPS_RegisterRxHandler(spy_rx_handler);

    HAL_UARTEx_RxEventCallback(&other, 10u);
    HAL_UARTEx_RxEventCallback(NULL, 10u);

    TEST_ASSERT_EQUAL_INT(0, s_rx_calls);
}

/* =========================================================================
 * UART error (ORE/noise/framing) on the bound UART re-arms reception;
 * on any other UART it does nothing.
 * ========================================================================= */

void test_Error_on_bound_uart_rearms(void)
{
    UART_HandleTypeDef huart = { .RxState = HAL_UART_STATE_READY };
    vd_AMS_GPS_Init(&huart);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    HAL_UART_ErrorCallback(&huart);
}

void test_Error_on_other_uart_is_ignored(void)
{
    UART_HandleTypeDef bound = {0};
    UART_HandleTypeDef other = {0};
    vd_AMS_GPS_Init(&bound);

    HAL_UART_ErrorCallback(&other);
    HAL_UART_ErrorCallback(NULL);
}

/* =========================================================================
 * Checked re-arm (2026-12-14): a refused arm call (HAL_BUSY / HAL_ERROR)
 * must show up in b_AMS_GPS_IsReceiving() so the task can restart it;
 * before, the GPS stayed dead until reboot without any sign.
 * ========================================================================= */

void test_StartReceive_refused_by_hal_reports_not_receiving(void)
{
    DMA_HandleTypeDef dma;
    UART_HandleTypeDef huart = {0};
    huart.hdmarx = &dma;
    vd_AMS_GPS_Init(&huart);

    HAL_UARTEx_ReceiveToIdle_DMA_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_BUSY);
    HAL_UARTEx_ReceiveToIdle_DMA_IgnoreArg_pData();

    TEST_ASSERT_FALSE(b_AMS_GPS_StartReceive());
    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

void test_StartReceive_it_refused_by_hal_reports_not_receiving(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_ERROR);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    TEST_ASSERT_FALSE(b_AMS_GPS_StartReceive());
    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

void test_Init_clears_the_receiving_flag(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();
    TEST_ASSERT_TRUE(b_AMS_GPS_StartReceive());

    vd_AMS_GPS_Init(&huart);

    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

void test_RxEvent_rearm_refused_reports_not_receiving(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    vd_AMS_GPS_RegisterRxHandler(spy_rx_handler);

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_BUSY);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    HAL_UARTEx_RxEventCallback(&huart, 70u);

    TEST_ASSERT_EQUAL_INT(1, s_rx_calls);
    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

void test_RxEvent_counts_bursts_on_the_bound_uart_only(void)
{
    UART_HandleTypeDef bound = {0};
    UART_HandleTypeDef other = {0};
    vd_AMS_GPS_Init(&bound);
    vd_AMS_GPS_RegisterRxHandler(NULL);
    uint32_t ui32_before = ui32_AMS_GPS_GetBurstCount();

    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&bound, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();
    HAL_UARTEx_RxEventCallback(&bound, 70u);
    HAL_UARTEx_RxEventCallback(&other, 70u);

    TEST_ASSERT_EQUAL_UINT32(ui32_before + 1u, ui32_AMS_GPS_GetBurstCount());
}

/* A non-blocking error (noise / framing in IT mode) leaves the reception
 * running (RxState BUSY_RX): no arm call, still receiving. */
void test_Error_with_reception_still_running_does_not_rearm(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);
    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();
    TEST_ASSERT_TRUE(b_AMS_GPS_StartReceive());

    huart.RxState = HAL_UART_STATE_BUSY_RX;
    HAL_UART_ErrorCallback(&huart);

    TEST_ASSERT_TRUE(b_AMS_GPS_IsReceiving());
}

/* =========================================================================
 * RestartReceive: UART IRQ masked, reception aborted, armed again, IRQ back.
 * ========================================================================= */

void test_Restart_on_usart6_masks_irq_aborts_and_rearms(void)
{
    DMA_HandleTypeDef dma;
    UART_HandleTypeDef huart = { .Instance = USART6, .hdmarx = &dma };
    HAL_NVIC_SetPriority_Expect(USART6_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ_Expect(USART6_IRQn);
    vd_AMS_GPS_Init(&huart);

    HAL_NVIC_DisableIRQ_Expect(USART6_IRQn);
    HAL_UART_AbortReceive_ExpectAndReturn(&huart, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_DMA_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_DMA_IgnoreArg_pData();
    HAL_NVIC_EnableIRQ_Expect(USART6_IRQn);

    TEST_ASSERT_TRUE(b_AMS_GPS_RestartReceive());
    TEST_ASSERT_TRUE(b_AMS_GPS_IsReceiving());
}

void test_Restart_refused_by_hal_reports_not_receiving_and_unmasks_irq(void)
{
    UART_HandleTypeDef huart = { .Instance = USART3 };
    HAL_NVIC_SetPriority_Expect(USART3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ_Expect(USART3_IRQn);
    vd_AMS_GPS_Init(&huart);

    HAL_NVIC_DisableIRQ_Expect(USART3_IRQn);
    HAL_UART_AbortReceive_ExpectAndReturn(&huart, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_BUSY);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();
    HAL_NVIC_EnableIRQ_Expect(USART3_IRQn);

    TEST_ASSERT_FALSE(b_AMS_GPS_RestartReceive());
    TEST_ASSERT_FALSE(b_AMS_GPS_IsReceiving());
}

void test_Restart_on_other_uart_touches_no_irq(void)
{
    UART_HandleTypeDef huart = {0};
    vd_AMS_GPS_Init(&huart);

    HAL_UART_AbortReceive_ExpectAndReturn(&huart, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_ExpectAndReturn(&huart, NULL, GPS_DMA_BUF_SIZE, HAL_OK);
    HAL_UARTEx_ReceiveToIdle_IT_IgnoreArg_pData();

    TEST_ASSERT_TRUE(b_AMS_GPS_RestartReceive());
}
