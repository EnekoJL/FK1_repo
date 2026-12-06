/**
 * @file    AMS_Logger_Task.h
 * @brief   Middleware RTOS Task: event-driven binary SD logger (black box).
 *
 *  Producers (any task, or an ISR at priority >= configMAX_SYSCALL_INTERRUPT_PRIORITY)
 *  call b_Logger_WriteEvent(). Records go into a static N-block pool
 *  (Algorithms/AMS_log_buffer.h) under a short critical section — producers
 *  never block. This task flushes sealed blocks to the SD card with
 *  sector-aligned f_write and rate-limited f_sync.
 *
 *  This is a deliberate exception to the "tasks only talk through the Broker"
 *  rule — see docs/architecture/Architecture_Overview.md §5 and
 *  docs/Tasks/AMS_Logger_Task/README.md.
 *
 *  Enabled by TASK_SD_CARD_ENABLE in AMS_task_config.h.
 */

#ifndef MIDDLEWARE_AMS_LOGGER_TASK_H_
#define MIDDLEWARE_AMS_LOGGER_TASK_H_

#include <stdint.h>
#include <stdbool.h>
#include "Algorithms/AMS_log_format.h"
#include "Algorithms/AMS_log_file_list.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Resets the buffer pool and statistics. Call once from the Logger
 *        thread, before vd_Logger_Manager_TaskProcess().
 */
void vd_Logger_Task_Init(void);

/**
 * @brief One wake of the logger thread: Broker health check, start / stop
 *        recording if the request changed (AMS_logger_policy.h), then, while
 *        recording, latency seal + write sealed blocks + rate-limited f_sync.
 *        Called by vd_Logger_Manager_TaskProcess(); public for host tests.
 */
void vd_Logger_Task_Step(void);

/**
 * @brief Logger thread loop: waits for a thread flag (block sealed / record
 *        request) or LOG_MAX_LATENCY_MS, then vd_Logger_Task_Step(). Never returns.
 *
 *        Idle until recording is requested (vd_Logger_SetRecording). On
 *        start: mount, open a new empty YYYYMMDD_HHMMSS.bin or session_NNN.bin
 *        (retried every ~2 s while there is no card), write the file header.
 *        While recording: write sealed blocks, f_sync every
 *        LOGGER_SD_SYNC_PERIOD_MS (AMS_DataTypes.h) / LOG_SYNC_EVERY_N_BLOCKS.
 *        On stop: flush everything in RAM, f_sync, f_close.
 */
void vd_Logger_Manager_TaskProcess(void);

/**
 * @brief Requests recording on/off. Any task (not ISR). Non-blocking: the
 *        logger thread acts on it on its next wake. Safe to call before the
 *        logger thread starts, or when TASK_SD_CARD_ENABLE == 0 (no effect).
 */
void vd_Logger_SetRecording(bool b_record);

/**
 * @brief true while a file is open and events are being accepted. Can stay
 *        false after a start request (e.g. no SD card): shown on the dashboard (REC chip).
 */
bool b_Logger_IsRecording(void);

/** @brief SD write errors since boot (saturating). For the dashboard. Any task. */
uint8_t ui8_Logger_GetWriteErrors(void);

/** @brief Records dropped because the RAM pool was full, since boot. Any task. */
uint32_t ui32_Logger_GetDroppedRecords(void);

/**
 * @brief  Copies the list of the newest log files on the card (newest
 *         first, the one being recorded on top) for the dashboard FILES
 *         page. Any task, never blocks (short critical section). NULL ignored.
 *         Empty until the logger thread has read the card (first wake, and
 *         again at every recording start).
 */
void vd_Logger_GetFileList(LogFileList_t *p_out);

/**
 * @brief  FAT timestamp for FatFs get_fattime() (FATFS/App/fatfs.c): the GPS
 *         UTC date / time from the Broker, so the modification time of a log
 *         file = its last f_sync / f_close and the FILES page gets its exact
 *         duration. 0 without a valid GPS date (FatFs then stores no time).
 *         Called by FatFs inside the logger thread (Broker read, <= 50 ms).
 */
uint32_t ui32_Logger_GetFatTime(void);   /* 0 also when the GPS domain is stale */

/**
 * @brief Appends one event to the log. Never blocks. Returns false (not
 *        counted as a drop) while not recording.
 *
 *        Callable from any task and from ISRs whose priority is at or below
 *        configMAX_SYSCALL_INTERRUPT_PRIORITY (e.g. CAN2 RX0 at 5).
 *
 * @param  ui8_source_id  LogSourceId_t (not LOG_SRC_PAD).
 * @param  p_payload      One of the LogPayload*_t structs from AMS_log_format.h.
 * @param  ui8_len        sizeof(the payload struct), <= LOG_MAX_PAYLOAD_B.
 * @retval true   record stored.
 * @retval false  logger not ready yet (no card / not started), SD stall
 *                (record dropped and counted), or invalid arguments.
 */
bool b_Logger_WriteEvent(uint8_t ui8_source_id, const void *p_payload, uint8_t ui8_len);

#ifdef __cplusplus
}
#endif

#endif /* MIDDLEWARE_AMS_LOGGER_TASK_H_ */
