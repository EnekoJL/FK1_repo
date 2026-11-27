/**
 * @file    AMS_Console.h
 * @brief   Line-atomic console output. Modules use AMS_LOG / AMS_LOG_ERROR
 *          (AMS_log.h), not these functions directly.
 *
 *          vd_Console_Log() formats the whole line into a local buffer and
 *          sends it in one piece: blocking UART transmit of the whole line,
 *          under a mutex once the scheduler runs (direct before it).
 *          (Testing_FK1: no LiveLink, so the UART path is the only one.)
 *          So lines from different tasks never interleave, and the newlib
 *          stdout buffer (not reentrant here, Backlog P3) is not used.
 */
#ifndef MIDDLEWARE_AMS_CONSOLE_H_
#define MIDDLEWARE_AMS_CONSOLE_H_

#include <stdint.h>
#include "main.h"   /* UART_HandleTypeDef */

#define CONSOLE_LINE_MAX_B      160u   /**< longer lines are cut and end with "...\r\n" */
#define CONSOLE_LOCK_TIMEOUT_MS  50u   /**< a line that cannot get the UART in time is dropped (counted) */

/** @brief Binds the UART (USART3) and creates the mutex. Call once from main() (USER CODE 2). */
void vd_Console_Init(UART_HandleTypeDef *p_huart);

/** @brief printf-style; sends the whole line atomically. Safe from any task (not from ISRs). */
void vd_Console_Log(const char *s_format, ...) __attribute__((format(printf, 1, 2)));

/** @brief Lines dropped (UART busy too long or not initialised). */
uint32_t ui32_Console_GetDropped(void);

#endif /* MIDDLEWARE_AMS_CONSOLE_H_ */
