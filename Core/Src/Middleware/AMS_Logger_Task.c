/**
 * @file    AMS_Logger_Task.c
 * @brief   Middleware RTOS Task: event-driven binary SD logger (black box).
 *          See AMS_Logger_Task.h and docs/Tasks/AMS_Logger_Task/README.md.
 *
 *          Recording is started/stopped on request (vd_Logger_SetRecording):
 *          start = new YYYYMMDD_HHMMSS.bin (or session_NNN.bin) + file header,
 *          stop = flush everything, f_sync, f_close. One file per recording session.
 *
 *          Also keeps the list of the newest .bin files on the card for the
 *          dashboard FILES page (Algorithms/AMS_log_file_list.h): read from
 *          the root folder on the first wake (and again at the first start
 *          if there was no card then), plus the file being recorded, whose
 *          size and duration are updated as blocks are written.
 *
 * @author  Eneko Juanena
 */

#include "Middleware/AMS_Logger_Task.h"
#include "Middleware/AMS_DataBroker.h"
#include "Algorithms/AMS_log_buffer.h"
#include "Algorithms/AMS_log_payloads.h"
#include "Algorithms/AMS_logger_policy.h"
#include "Algorithms/AMS_log_file_list.h"
#include "Drivers_Custom/AMS_SD_driver.h"
#include "AMS_DataTypes.h"       /* LOGGER_SD_SYNC_PERIOD_MS */
#include "main.h"          /* __get_IPSR() via CMSIS core */
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

#define LOG_FLAG_BLOCK_READY      0x0001U  /**< A producer sealed a block */
#define LOG_FLAG_RECORD_CHANGED   0x0002U  /**< vd_Logger_SetRecording() was called */
#define LOG_MAX_LATENCY_MS        2000U  /**< Partial block force-sealed after this -> bounds RAM-only data */
#define LOG_SYNC_EVERY_N_BLOCKS   4U

/* .bss, main SRAM. NEVER CCMRAM: the SDIO DMA2 stream has no bus path to CCM.
 * aligned(4): the SDIO DMA runs with word memory alignment and no scratch
 * buffer, and blocks are the first member of the pool (see AMS_log_buffer.h). */
static LogBufferPool_t   s_log_pool __attribute__((aligned(4)));
static osThreadId_t      s_logger_thread = NULL;
static LogPayloadStats_t s_stats;

/* Producers may append only while this is true. Read and written inside the
 * pool's critical section, so a stop can't race a half-finished append. */
static volatile bool     s_b_logger_accepting = false;

/* Requested by vd_Logger_SetRecording() (any task), acted on by the logger
 * thread. A request made before the thread runs is not lost: the thread
 * compares requested vs. actual on every wake. */
static volatile bool     s_b_record_requested = false;

/* Actual state, written only by the logger thread. */
static volatile bool     s_b_logger_recording = false;

/* Logger-thread-only bookkeeping for the current file */
static uint32_t          s_ui32_last_flush_ms  = 0U;
static uint32_t          s_ui32_last_sync_ms   = 0U;
static uint8_t           s_ui8_blocks_unsynced = 0U;

/* FILES page list. Written by the logger thread, copied out by the GUI
 * (vd_Logger_GetFileList): every change and the copy are in a critical section. */
static LogFileList_t     s_file_list;
static LogFileList_t     s_scan_list;            /* built here, then swapped in */
static bool              s_b_files_scan_tried = false;
static uint32_t          s_ui32_file_start_ms = 0U;

/* =========================================================================
 * PRIVATE HELPERS
 * ========================================================================= */

/* Reads the root folder into the list (newest .bin files). Card mounted. */
static void prv_scan_files(void)
{
    vd_LogFileList_Clear(&s_scan_list);
    if (!b_SD_Card_OpenRootDir()) {
        return;
    }
    SD_DirEntry_t dir_entry;
    LogFileEntry_t file;
    while (b_SD_Card_ReadDirEntry(&dir_entry)) {
        if (dir_entry.b_is_dir || !b_LogFileList_ParseName(dir_entry.s_name, &file)) {
            continue;
        }
        file.ui32_size_B = dir_entry.ui32_size_B;
        vd_LogFileList_SetDurationFromFat(&file, dir_entry.ui16_fat_date, dir_entry.ui16_fat_time);
        vd_LogFileList_InsertSorted(&s_scan_list, &file);
    }
    vd_SD_Card_CloseDir();

    taskENTER_CRITICAL();
    s_file_list = s_scan_list;
    taskEXIT_CRITICAL();
}

/* Marks the file on top as no longer being written. */
static void prv_list_close_current(void)
{
    taskENTER_CRITICAL();
    if ((s_file_list.ui8_count > 0U) && s_file_list.entries[0].b_recording) {
        s_file_list.entries[0].b_recording = false;
    }
    taskEXIT_CRITICAL();
}

/* The file just opened goes on top of the list, recording. */
static void prv_list_add_current(const char *s_name)
{
    LogFileEntry_t file;
    if (!b_LogFileList_ParseName(s_name, &file)) {
        return;
    }
    file.b_recording = true;
    file.e_duration = (uint8_t)LOG_FILE_DURATION_EXACT;
    s_ui32_file_start_ms = osKernelGetTickCount();
    prv_list_close_current();
    taskENTER_CRITICAL();
    vd_LogFileList_PushNewest(&s_file_list, &file);
    taskEXIT_CRITICAL();
}

/* Size of the file being recorded grows by ui32_added_B; duration from the tick. */
static void prv_list_update_current(uint32_t ui32_added_B)
{
    const uint32_t ui32_elapsed_s = (osKernelGetTickCount() - s_ui32_file_start_ms) / 1000U;
    taskENTER_CRITICAL();
    if ((s_file_list.ui8_count > 0U) && s_file_list.entries[0].b_recording) {
        s_file_list.entries[0].ui32_size_B += ui32_added_B;
        s_file_list.entries[0].ui32_duration_s = ui32_elapsed_s;
    }
    taskEXIT_CRITICAL();
}

static bool prv_open_new_file(void)
{
    char s_name[32];
    GPS_Data_t gps = {0};
    (void)b_Broker_Get_GPSData(&gps);

    if (!b_SD_Card_Mount()) {
        return false;
    }
    /* Read the folder again at every start: a card swapped or missing at boot,
     * or a scan cut by a read error, is fixed here (a few ms per sector of names). */
    prv_scan_files();

    /* Find next available filename: YYYYMMDD_HHMMSS.bin (or session_NNN.bin fallback) */
    bool b_found = false;
    for (uint16_t ui16_idx = 0U; ui16_idx < 1000U; ui16_idx++) {
        if (!b_LogPayload_FormatFilename(&gps, ui16_idx, s_name, (uint8_t)sizeof(s_name))) {
            return false;
        }
        if (!b_SD_Card_FileExists(s_name)) {
            b_found = true;
            break;
        }
    }

    if (!b_found) {
        return false;
    }

    /* Always a NEW, empty file: offset 0 keeps every block sector-aligned.
     * Never append to an existing file whose size isn't a multiple of 512. */
    if (!b_SD_Card_OpenLogFile(s_name)) {
        return false;
    }
    prv_list_add_current(s_name);
    return true;
}

static void prv_count_error(void)
{
    if (s_stats.ui8_write_errors < UINT8_MAX) {
        s_stats.ui8_write_errors++;
    }
}

static void prv_write_file_header(void)
{
    const LogPayloadFileHeader_t header = LogPayload_FileHeader((uint8_t)LOG_NUM_BLOCKS);
    (void)b_Logger_WriteEvent(LOG_SRC_FILE_HEADER, &header, (uint8_t)sizeof(header));
}

/* A Broker Get/Update that timed out means some task held a mutex too long.
 * Logged in the next LOGGER_STATS record (Testing_FK1: no LED manager). */
static void prv_check_broker_health(void)
{
    const uint32_t ui32_faults = ui32_Broker_GetFaultCount();

    s_stats.ui16_broker_faults = (ui32_faults > UINT16_MAX) ? (uint16_t)UINT16_MAX : (uint16_t)ui32_faults;
}

static void prv_emit_stats(void)
{
    taskENTER_CRITICAL();
    s_stats.ui32_dropped_records = s_log_pool.ui32_dropped_records;
    s_stats.ui8_full_count_max   = s_log_pool.ui8_full_count_max;
    taskEXIT_CRITICAL();
    (void)b_Logger_WriteEvent(LOG_SRC_LOGGER_STATS, &s_stats, (uint8_t)sizeof(s_stats));
}

/* Writes every sealed block to the card, oldest first.
 * false = a write failed; that block is kept (not released). */
static bool prv_write_sealed_blocks(void)
{
    for (;;) {
        taskENTER_CRITICAL();
        uint8_t *p_block = p_LogBuf_PeekSealed(&s_log_pool);
        taskEXIT_CRITICAL();
        if (p_block == NULL) {
            return true;
        }

        /* The block stays sealed during f_write -> producers can't touch it */
        const uint32_t ui32_t0_ms = osKernelGetTickCount();
        if (!b_SD_Card_WriteBlock(p_block, LOG_BLOCK_SIZE_B)) {
            prv_count_error();
            return false;
        }
        /* By value (ui16_LogPolicy_MaxMs): s_stats is packed, a member pointer may be unaligned */
        s_stats.ui16_max_write_ms = ui16_LogPolicy_MaxMs(s_stats.ui16_max_write_ms, osKernelGetTickCount() - ui32_t0_ms);

        memset(p_block, 0, LOG_BLOCK_SIZE_B); /* Invariant: free blocks are zero */
        taskENTER_CRITICAL();
        vd_LogBuf_Release(&s_log_pool);
        taskEXIT_CRITICAL();

        s_ui8_blocks_unsynced++;
        s_ui32_last_flush_ms = osKernelGetTickCount();
        prv_list_update_current(LOG_BLOCK_SIZE_B);
    }
}

/* Empties the pool without writing it (card gone during a stop). */
static void prv_discard_all_blocks(void)
{
    taskENTER_CRITICAL();
    (void)b_LogBuf_Seal(&s_log_pool);
    taskEXIT_CRITICAL();

    for (;;) {
        taskENTER_CRITICAL();
        uint8_t *p_block = p_LogBuf_PeekSealed(&s_log_pool);
        taskEXIT_CRITICAL();
        if (p_block == NULL) {
            return;
        }
        memset(p_block, 0, LOG_BLOCK_SIZE_B);
        taskENTER_CRITICAL();
        vd_LogBuf_Release(&s_log_pool);
        taskEXIT_CRITICAL();
    }
}

/* Opens a new file and starts accepting events. If there is no card, stays
 * stopped: the request is still pending and is retried on the next wake. */
static void prv_start_recording(void)
{
    if (!prv_open_new_file()) {
        return;
    }
    s_ui32_last_flush_ms  = osKernelGetTickCount();
    s_ui32_last_sync_ms   = s_ui32_last_flush_ms;
    s_ui8_blocks_unsynced = 0U;

    taskENTER_CRITICAL();
    s_b_logger_accepting = true;
    taskEXIT_CRITICAL();
    s_b_logger_recording = true;
    prv_write_file_header();
}

/* Stops accepting, writes everything still in RAM, closes the file.
 * Pulling power right after a stop loses nothing. */
static void prv_stop_recording(void)
{
    prv_emit_stats(); /* Last record of the file: this session's figures */

    taskENTER_CRITICAL();
    s_b_logger_accepting = false;
    taskEXIT_CRITICAL();

    /* Two passes: if every block was sealed, the first seal fails and the
     * partial active block only becomes sealable after the first write pass. */
    for (uint8_t ui8_pass = 0U; ui8_pass < 2U; ui8_pass++) {
        taskENTER_CRITICAL();
        (void)b_LogBuf_Seal(&s_log_pool);
        taskEXIT_CRITICAL();
        if (!prv_write_sealed_blocks()) {
            prv_discard_all_blocks();
            break;
        }
    }

    if (!b_SD_Card_Sync()) {
        prv_count_error();
    }
    vd_SD_Card_CloseLogFile();
    prv_list_update_current(0U);
    prv_list_close_current();
    s_b_logger_recording = false;
}

/* One cycle while recording: latency seal, write sealed blocks, sync. */
static void prv_recording_step(void)
{
    if (b_LogPolicy_LatencySealDue(osKernelGetTickCount(), s_ui32_last_flush_ms, LOG_MAX_LATENCY_MS)) {
        taskENTER_CRITICAL();
        (void)b_LogBuf_Seal(&s_log_pool); /* Low data rate: don't sit on data in RAM */
        taskEXIT_CRITICAL();
    }

    if (!prv_write_sealed_blocks()) {
        /* The FIL is unusable after an f_write error (fp->err latched).
         * Keep the block, start a new file, retry on the next wake.
         * Producers drop (and count) while blocks back up. */
        vd_SD_Card_CloseLogFile();
        prv_list_close_current();
        if (prv_open_new_file()) {
            s_ui8_blocks_unsynced = 0U;
        }
        return;
    }

    /* Data sectors are on the card as soon as f_write returns (direct path,
     * FIL.buf never dirty). f_sync only commits FAT + dir entry, so it is
     * rate-limited instead of per block: bounded loss, far fewer stalls. */
    const uint32_t ui32_now_ms = osKernelGetTickCount();
    if (b_LogPolicy_SyncDue(s_ui8_blocks_unsynced, LOG_SYNC_EVERY_N_BLOCKS,
                            ui32_now_ms, s_ui32_last_sync_ms, LOGGER_SD_SYNC_PERIOD_MS)) {
        if (b_SD_Card_Sync()) {
            s_stats.ui16_max_sync_ms = ui16_LogPolicy_MaxMs(s_stats.ui16_max_sync_ms, osKernelGetTickCount() - ui32_now_ms);
            s_ui8_blocks_unsynced = 0U;
            s_ui32_last_sync_ms   = osKernelGetTickCount();
            prv_emit_stats(); /* Self-measurement goes into the log */
        } else {
            prv_count_error();
        }
    }
    prv_list_update_current(0U);   /* duration keeps counting between blocks */
}

/* =========================================================================
 * PUBLIC API
 * ========================================================================= */

void vd_Logger_Task_Init(void)
{
    vd_LogBuf_Init(&s_log_pool);
    memset(&s_stats, 0, sizeof(s_stats));
    vd_LogFileList_Clear(&s_file_list);
    s_b_files_scan_tried = false;
    s_logger_thread = osThreadGetId();
}

bool b_Logger_WriteEvent(uint8_t ui8_source_id, const void *p_payload, uint8_t ui8_len)
{
    LogAppendResult_t e_result = LOG_APPEND_INVALID;

    /* Critical section, not a mutex: bounded (<= 208 B memcpy, no memset — see
     * AMS_log_buffer.h invariants), never blocks the producer, legal from ISR.
     * The accepting check and the timestamp are inside it, so a stop can't
     * race an append and records stay monotonic in the buffer. Not
     * recording = return false, not counted as a drop. */
    if (__get_IPSR() != 0U) {
        const UBaseType_t ux_saved = taskENTER_CRITICAL_FROM_ISR();
        if (s_b_logger_accepting) {
            e_result = e_LogBuf_Append(&s_log_pool, (uint32_t)xTaskGetTickCountFromISR(),
                                       ui8_source_id, p_payload, ui8_len);
        }
        taskEXIT_CRITICAL_FROM_ISR(ux_saved);
    } else {
        taskENTER_CRITICAL();
        if (s_b_logger_accepting) {
            e_result = e_LogBuf_Append(&s_log_pool, (uint32_t)xTaskGetTickCount(),
                                       ui8_source_id, p_payload, ui8_len);
        }
        taskEXIT_CRITICAL();
    }

    if ((e_result == LOG_APPEND_OK_BLOCK_READY) && (s_logger_thread != NULL)) {
        (void)osThreadFlagsSet(s_logger_thread, LOG_FLAG_BLOCK_READY); /* ISR-safe in CMSIS-RTOS2 */
    }
    return (e_result == LOG_APPEND_OK) || (e_result == LOG_APPEND_OK_BLOCK_READY);
}

void vd_Logger_SetRecording(bool b_record)
{
    s_b_record_requested = b_record;
    if (s_logger_thread != NULL) {
        (void)osThreadFlagsSet(s_logger_thread, LOG_FLAG_RECORD_CHANGED);
    }
}

bool b_Logger_IsRecording(void)
{
    return s_b_logger_recording;
}

void vd_Logger_Task_Step(void)
{
    prv_check_broker_health();

    if (!s_b_files_scan_tried) {   /* first wake: list the card for the FILES page */
        s_b_files_scan_tried = true;
        if (b_SD_Card_Mount()) {
            prv_scan_files();
        }
    }

    switch (e_LogPolicy_RecordAction(s_b_record_requested, s_b_logger_recording)) {
    case LOGGER_ACTION_START:
        prv_start_recording();   /* no card: retried on the next wake */
        break;
    case LOGGER_ACTION_STOP:
        prv_stop_recording();
        break;
    default:
        break;
    }

    if (s_b_logger_recording) {
        prv_recording_step();
    }
}

void vd_Logger_Manager_TaskProcess(void)
{
    for (;;) {
        /* Sleep until a block is sealed, recording is toggled, or the latency
         * bound expires. Several events before we wake = one flag each: every
         * step handles "everything pending", not "one event". */
        (void)osThreadFlagsWait(LOG_FLAG_BLOCK_READY | LOG_FLAG_RECORD_CHANGED,
                                osFlagsWaitAny, LOG_MAX_LATENCY_MS);
        vd_Logger_Task_Step();
    }
}

uint8_t ui8_Logger_GetWriteErrors(void)
{
    return s_stats.ui8_write_errors;   /* single byte: atomic read */
}

uint32_t ui32_Logger_GetDroppedRecords(void)
{
    taskENTER_CRITICAL();
    const uint32_t ui32_dropped = s_log_pool.ui32_dropped_records;
    taskEXIT_CRITICAL();
    return ui32_dropped;
}

void vd_Logger_GetFileList(LogFileList_t *p_out)
{
    if (p_out == NULL) {
        return;
    }
    taskENTER_CRITICAL();
    *p_out = s_file_list;
    taskEXIT_CRITICAL();
}

uint32_t ui32_Logger_GetFatTime(void)
{
    /* Only a fresh GPS time: a frozen one (antenna off, receiver hung) would
     * stamp an early time and the FILES page would show a short, "exact"
     * duration. 0 = no time -> the page estimates it from the size. */
    AMS_Safety_Flags_t flags = {0};
    GPS_Data_t gps = {0};
    if (!b_Broker_Get_SafetyFlags(&flags) || !flags.b_gps_data_fresh ||
        !b_Broker_Get_GPSData(&gps)) {
        return 0U;
    }
    return ui32_LogFileList_FatTime(gps.ui16_year, gps.ui8_month, gps.ui8_day,
                                    gps.ui8_hour, gps.ui8_minute, gps.ui8_second);
}
