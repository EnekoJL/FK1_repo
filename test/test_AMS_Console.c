/**
 * @file    test_AMS_Console.c
 * @brief   Unit tests for Middleware/AMS_Console.c (line-atomic console output).
 *          Mocks CMSIS-RTOS (mutex, kernel state) and HAL_UART_Transmit (main.h).
 *          Testing_FK1: no LiveLink, every line goes to the UART.
 *
 *          ORDER MATTERS: the bound UART and the mutex are file statics; the
 *          "not initialised" test runs first.
 */

#include <string.h>
#include "unity.h"
#include "mock_cmsis_os.h"
#include "mock_main.h"
#include "Middleware/AMS_Console.h"

TEST_SOURCE_FILE("Middleware/AMS_Console.c")

USART_TypeDef stub_USART3, stub_USART6;
static UART_HandleTypeDef s_huart3 = {.Instance = &stub_USART3, .hdmarx = NULL};
static int s_mutex_token;

static char     s_sent[256];
static uint16_t s_sent_len;
static int      s_sent_calls;

static HAL_StatusTypeDef prv_uart(UART_HandleTypeDef *h, const uint8_t *p, uint16_t n, uint32_t t, int c)
{
    (void)h; (void)t; (void)c;
    (void)memcpy(s_sent, p, n);
    s_sent_len = n;
    s_sent_calls++;
    return HAL_OK;
}

void setUp(void)
{
    (void)memset(s_sent, 0, sizeof(s_sent));
    s_sent_len = 0u;
    s_sent_calls = 0;
}
void tearDown(void) {}

static void prv_init(void)
{
    vd_Console_Init(&s_huart3);   /* mutex already created by the first init: no new osMutexNew */
}

void test_Not_initialised_drops_the_line(void)
{
    vd_Console_Log("lost %d\r\n", 1);
    TEST_ASSERT_EQUAL_UINT32(1u, ui32_Console_GetDropped());
}

void test_Init_creates_the_mutex_once(void)
{
    osMutexNew_ExpectAndReturn(NULL, &s_mutex_token);
    vd_Console_Init(&s_huart3);
    vd_Console_Init(&s_huart3);   /* second init: no second mutex */
}

void test_The_whole_line_goes_to_the_uart_in_one_call(void)
{
    prv_init();
    osKernelGetState_ExpectAndReturn(osKernelInactive);
    HAL_UART_Transmit_Stub(prv_uart);
    vd_Console_Log("[GPS] Task initialized on %s @ %d baud\r\n", "USART6", 115200);
    TEST_ASSERT_EQUAL_INT(1, s_sent_calls);
    TEST_ASSERT_EQUAL_STRING("[GPS] Task initialized on USART6 @ 115200 baud\r\n", s_sent);
    TEST_ASSERT_EQUAL_UINT16(strlen(s_sent), s_sent_len);
}

void test_With_the_scheduler_the_line_goes_to_the_uart_under_the_mutex(void)
{
    prv_init();
    osKernelGetState_ExpectAndReturn(osKernelRunning);
    osMutexAcquire_ExpectAndReturn(&s_mutex_token, CONSOLE_LOCK_TIMEOUT_MS, osOK);
    HAL_UART_Transmit_Stub(prv_uart);
    osMutexRelease_ExpectAndReturn(&s_mutex_token, osOK);
    vd_Console_Log("[SD DRIVER] ERROR: mount (%d)\r\n", 3);
    TEST_ASSERT_EQUAL_INT(1, s_sent_calls);
    TEST_ASSERT_EQUAL_STRING("[SD DRIVER] ERROR: mount (3)\r\n", s_sent);
}

void test_Busy_uart_drops_the_line_instead_of_blocking(void)
{
    prv_init();
    const uint32_t ui32_before = ui32_Console_GetDropped();
    osKernelGetState_ExpectAndReturn(osKernelRunning);
    osMutexAcquire_ExpectAndReturn(&s_mutex_token, CONSOLE_LOCK_TIMEOUT_MS, osErrorTimeout);
    vd_Console_Log("dropped\r\n");
    TEST_ASSERT_EQUAL_INT(0, s_sent_calls);
    TEST_ASSERT_EQUAL_UINT32(ui32_before + 1u, ui32_Console_GetDropped());
}

void test_Before_the_scheduler_no_mutex(void)
{
    prv_init();
    osKernelGetState_ExpectAndReturn(osKernelInactive);
    HAL_UART_Transmit_Stub(prv_uart);
    vd_Console_Log("[LIVELINK] Thread not created\r\n");
    TEST_ASSERT_EQUAL_STRING("[LIVELINK] Thread not created\r\n", s_sent);
}

void test_Long_lines_are_cut_with_an_ellipsis(void)
{
    prv_init();
    osKernelGetState_ExpectAndReturn(osKernelInactive);
    HAL_UART_Transmit_Stub(prv_uart);
    char s_long[300];
    (void)memset(s_long, 'x', sizeof(s_long) - 1u);
    s_long[sizeof(s_long) - 1u] = '\0';
    vd_Console_Log("%s", s_long);
    TEST_ASSERT_EQUAL_UINT16(CONSOLE_LINE_MAX_B - 1u, s_sent_len);
    TEST_ASSERT_EQUAL_MEMORY("...\r\n", &s_sent[CONSOLE_LINE_MAX_B - 6u], 5u);
}

void test_Null_or_empty_format_sends_nothing(void)
{
    prv_init();
    HAL_UART_Transmit_Stub(prv_uart);
    vd_Console_Log(NULL);
    vd_Console_Log("%s", "");
    TEST_ASSERT_EQUAL_INT(0, s_sent_calls);
}
