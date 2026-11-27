/**
 * @file    AMS_Console.c
 * @brief   Line-atomic console output. See AMS_Console.h and AMS_log.h.
 */

#include "Middleware/AMS_Console.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"

static UART_HandleTypeDef *s_phuart = NULL;
static osMutexId_t         s_mutex  = NULL;
static uint32_t            s_ui32_dropped = 0u;

void vd_Console_Init(UART_HandleTypeDef *p_huart)
{
    s_phuart = p_huart;
    if (s_mutex == NULL) {
        s_mutex = osMutexNew(NULL);
    }
}

/** Formats into p_line; a cut line ends with "...\r\n". Returns the length. */
static uint16_t prv_format(char *p_line, const char *s_format, va_list args)
{
    const int32_t i32_len = (int32_t)vsnprintf(p_line, CONSOLE_LINE_MAX_B, s_format, args);
    if (i32_len < 0) {
        return 0u;
    }
    if ((uint32_t)i32_len >= CONSOLE_LINE_MAX_B) {
        (void)memcpy(&p_line[CONSOLE_LINE_MAX_B - 6u], "...\r\n", 6u);   /* includes the '\0' */
        return (uint16_t)(CONSOLE_LINE_MAX_B - 1u);
    }
    return (uint16_t)i32_len;
}

/** The whole line on the UART, under the mutex once the scheduler runs. */
static void prv_write_uart(const char *p_line, uint16_t ui16_len)
{
    if (s_phuart == NULL) {
        s_ui32_dropped++;
        return;
    }
    const bool b_locked = (osKernelGetState() == osKernelRunning) && (s_mutex != NULL);
    if (b_locked && (osMutexAcquire(s_mutex, CONSOLE_LOCK_TIMEOUT_MS) != osOK)) {
        s_ui32_dropped++;
        return;
    }
    (void)HAL_UART_Transmit(s_phuart, (const uint8_t *)p_line, ui16_len, CONSOLE_LOCK_TIMEOUT_MS);
    if (b_locked) {
        (void)osMutexRelease(s_mutex);
    }
}

void vd_Console_Log(const char *s_format, ...)
{
    if (s_format == NULL) {
        return;
    }
    char s_line[CONSOLE_LINE_MAX_B];
    va_list args;
    va_start(args, s_format);
    const uint16_t ui16_len = prv_format(s_line, s_format, args);
    va_end(args);
    if (ui16_len == 0u) {
        return;
    }
    prv_write_uart(s_line, ui16_len);   /* Testing_FK1: no LiveLink, plain UART */
}

uint32_t ui32_Console_GetDropped(void)
{
    return s_ui32_dropped;
}
