/**
 * @file    task.h  (TEST-ONLY STUB — not the real vendor header)
 *
 * The real task.h (Middlewares/Third_Party/FreeRTOS/Source/include/task.h)
 * declares the full FreeRTOS task API. This project's Middleware layer
 * only ever uses two macros from it directly (everywhere else goes through
 * the CMSIS-RTOS v2 wrapper, see cmsis_os.h in this directory):
 * taskENTER_CRITICAL()/taskEXIT_CRITICAL(), used for short read-modify-
 * write sections shared between tasks (e.g. AMS_Led_Task.c's per-channel
 * state, AMS_adc_driver.c's shadow buffer).
 *
 * On host, there is no real interrupt controller to mask — these are
 * no-ops here. That's correct for what's being tested: the logic inside
 * the critical section, not the actual interrupt-masking mechanism (which
 * only exists on target hardware).
 */
#ifndef TASK_H_
#define TASK_H_

#include <stdint.h>

#define taskENTER_CRITICAL()  ((void)0)
#define taskEXIT_CRITICAL()   ((void)0)

/* ISR-safe variant (also valid from a task): used by AMS_LiveLink_Task.c's
 * console ring, which printf can reach from any context. */
#define taskENTER_CRITICAL_FROM_ISR()      ((UBaseType_t)0u)
#define taskEXIT_CRITICAL_FROM_ISR(x)      ((void)(x))

/* Tick getters (AMS_Logger_Task.c timestamps). Plain prototypes, not mocked:
 * the test that needs them defines them (test_AMS_Logger_Task.c does). */
typedef uint32_t TickType_t;            /* configUSE_16_BIT_TICKS 0 */
TickType_t xTaskGetTickCount(void);
TickType_t xTaskGetTickCountFromISR(void);

#endif /* TASK_H_ */
