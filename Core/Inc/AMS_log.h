/**
 * @file    AMS_log.h
 * @brief   Console logging for every layer. Use these, never printf.
 *
 *          AMS_LOG(...)        information: only in the Debug build (DEBUG defined
 *                              by the CubeIDE Debug configuration). In Release it
 *                              compiles to nothing (arguments still type-checked,
 *                              so no "unused variable" warnings).
 *          AMS_LOG_ERROR(...)  errors and warnings that must reach the console in
 *                              every build (SD failure, BMS fault, Broker write
 *                              failed, simulated data…). Use for rare events only.
 *
 *          Both format the whole line first and send it in one piece
 *          (Middleware/AMS_Console.c), so lines from different tasks never mix,
 *          with or without LiveLink. Same rate rule as before: never more than
 *          1 Hz from a real-time loop.
 *
 *          Testing_FK1: AMS_CONSOLE_ENABLE (default 0) silences both.
 *
 *          Host tests (TEST defined) map both to printf, so modules keep their
 *          tests without a console mock.
 */
#ifndef AMS_LOG_H_
#define AMS_LOG_H_

#if defined(TEST)
#include <stdio.h>
#define AMS_LOG(...)        ((void)printf(__VA_ARGS__))
#define AMS_LOG_ERROR(...)  ((void)printf(__VA_ARGS__))
#else
#include "Middleware/AMS_Console.h"
/* Testing_FK1: master switch of the serial console (USART3). 0 = nothing is
 * printed in any build (calls compile to nothing, arguments still
 * type-checked). Set it to 1, or build with -DAMS_CONSOLE_ENABLE=1, to get
 * the lines back while developing. */
#ifndef AMS_CONSOLE_ENABLE
#define AMS_CONSOLE_ENABLE  0
#endif
#define AMS_LOG_OFF_(...)   do { if (0) { vd_Console_Log(__VA_ARGS__); } } while (0)
#if AMS_CONSOLE_ENABLE && defined(DEBUG)
#define AMS_LOG(...)        vd_Console_Log(__VA_ARGS__)
#else
#define AMS_LOG(...)        AMS_LOG_OFF_(__VA_ARGS__)
#endif
#if AMS_CONSOLE_ENABLE
#define AMS_LOG_ERROR(...)  vd_Console_Log(__VA_ARGS__)
#else
#define AMS_LOG_ERROR(...)  AMS_LOG_OFF_(__VA_ARGS__)
#endif
#endif

#endif /* AMS_LOG_H_ */
