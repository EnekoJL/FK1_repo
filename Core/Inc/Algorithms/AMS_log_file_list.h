/**
 * @file    AMS_log_file_list.h
 * @brief   List of the SD log files (.bin) for the dashboard FILES page.
 *          Pure: no HAL, no FreeRTOS, no FatFs. AMS_Logger_Task.c reads the
 *          card folder (AMS_SD_driver) and the file it records, and keeps
 *          the list with these functions.
 *
 *          File names (b_LogPayload_FormatFilename):
 *            YYYYMMDD_HHMMSS.bin, YYYYMMDD_HHMMSS_N.bin  start time, GPS UTC
 *            session_NNN.bin                             no GPS date / time
 *          Newest first: dated files by start time, then the session_NNN
 *          files (no time) by number. The file being recorded goes on top.
 *
 *          Duration of a file read from the card = FAT modification time
 *          (stamped from the GPS UTC by get_fattime() at every f_sync /
 *          f_close) minus the start time in the name, 2 s resolution. Files
 *          without a usable FAT time get an estimate from their size.
 */

#ifndef AMS_LOG_FILE_LIST_H_
#define AMS_LOG_FILE_LIST_H_

#include <stdbool.h>
#include <stdint.h>

#define LOG_FILE_LIST_MAX            8U     /**< Newest files kept (rows on the FILES page)  */
#define LOG_FILE_EST_RATE_B_PER_S    6000U  /**< Typical log rate for the size-based estimate
                                                 (README: ~6 KB/s with the Sevcon on)       */
#define LOG_FILE_MAX_EXACT_S         86400U /**< Longer FAT - name differences are not trusted */
#define LOG_FILE_FAT_MIN_YEAR        2024U  /**< Same lower bound as the file names           */

/** How ui32_duration_s was obtained. */
typedef enum {
    LOG_FILE_DURATION_NONE      = 0,  /**< Unknown (empty file, no time): shown "---"     */
    LOG_FILE_DURATION_ESTIMATED = 1,  /**< size / LOG_FILE_EST_RATE_B_PER_S: shown "~"    */
    LOG_FILE_DURATION_EXACT     = 2   /**< FAT time - name time, or measured while recording */
} LogFileDuration_t;

/** One log file. Date / time = start, UTC, from the name (b_has_time). */
typedef struct {
    bool     b_has_time;       /**< false = session_NNN.bin                         */
    bool     b_recording;      /**< the logger is writing this file now             */
    uint8_t  e_duration;       /**< LogFileDuration_t                               */
    uint8_t  ui8_month;
    uint8_t  ui8_day;
    uint8_t  ui8_hour;
    uint8_t  ui8_minute;
    uint8_t  ui8_second;
    uint16_t ui16_year;
    uint16_t ui16_index;       /**< _N collision suffix (0 = none) or session number */
    uint32_t ui32_size_B;
    uint32_t ui32_duration_s;
} LogFileEntry_t;

/** Newest LOG_FILE_LIST_MAX files, entries[0] = newest. */
typedef struct {
    LogFileEntry_t entries[LOG_FILE_LIST_MAX];
    uint8_t        ui8_count;        /**< valid entries                         */
    uint16_t       ui16_total_files; /**< log files seen, also the ones not kept */
} LogFileList_t;

/** @brief Empties the list (NULL ignored). */
void vd_LogFileList_Clear(LogFileList_t *p_list);

/**
 * @brief  Reads a log file name into p_entry (time fields, index; size and
 *         duration set to 0 / NONE, not recording). ".bin" or ".BIN".
 * @retval false  not a log file name (or NULL): p_entry left zeroed.
 */
bool b_LogFileList_ParseName(const char *s_name, LogFileEntry_t *p_entry);

/**
 * @brief  Inserts a file read from the card in newest-first order. When the
 *         list is full the oldest is dropped (or p_entry, if it is older
 *         than all). Counts it in ui16_total_files either way.
 */
void vd_LogFileList_InsertSorted(LogFileList_t *p_list, const LogFileEntry_t *p_entry);

/** @brief Puts p_entry on top (the file just opened); the oldest falls off when full. */
void vd_LogFileList_PushNewest(LogFileList_t *p_list, const LogFileEntry_t *p_entry);

/**
 * @brief  Sets the duration of a file read from the card: EXACT from its FAT
 *         modification date / time when that is valid and 0..LOG_FILE_MAX_EXACT_S
 *         after the start in the name (-1 s = 0: FAT has 2 s steps), else ESTIMATED from ui32_size_B, else
 *         NONE (empty file). Set ui32_size_B first.
 */
void vd_LogFileList_SetDurationFromFat(LogFileEntry_t *p_entry, uint16_t ui16_fat_date, uint16_t ui16_fat_time);

/**
 * @brief  FAT timestamp (FatFs get_fattime() format: year-1980 << 25,
 *         month << 21, day << 16, hour << 11, minute << 5, second / 2).
 * @retval 0  invalid date / time or year < LOG_FILE_FAT_MIN_YEAR (FatFs then
 *            writes no usable time; the list falls back to the estimate).
 */
uint32_t ui32_LogFileList_FatTime(uint16_t ui16_year, uint8_t ui8_month, uint8_t ui8_day,
                                  uint8_t ui8_hour, uint8_t ui8_minute, uint8_t ui8_second);

#endif /* AMS_LOG_FILE_LIST_H_ */
