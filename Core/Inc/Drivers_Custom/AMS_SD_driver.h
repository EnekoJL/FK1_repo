/*
 * @file    AMS_SD_driver.h
 * @brief   Custom MicroSD driver interface for FATFS.
 */

#ifndef SD_CARD_H_
#define SD_CARD_H_

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdbool.h>

/* Function prototypes -------------------------------------------------------*/
/**
 * @brief  Mounts FATFS filesystem on MicroSD.
 * @retval bool: true on successful mount, false otherwise.
 */
bool b_SD_Card_Mount(void);

/**
 * @brief  Opens a new empty file for writing (FA_CREATE_NEW).
 * @param  s_filename: Target filename.
 * @retval bool: true on successful creation.
 */
bool b_SD_Card_OpenLogFile(const char* s_filename);

/**
 * @brief  Writes one pre-built binary block WITHOUT f_sync (event logger).
 *         p_data MUST be 4-byte aligned and the file pointer sector-aligned:
 *         FatFs then hands p_data straight to the SDIO DMA (sd_diskio.c has
 *         ENABLE_SCRATCH_BUFFER off, DMA runs with word memory alignment).
 *         Refuses to write if the file pointer is not on a sector boundary.
 * @param  p_data: Block to write.
 * @param  ui32_len_B: Block length in bytes (multiple of 512).
 * @retval bool: true if the whole block was written (short write = disk full).
 */
bool b_SD_Card_WriteBlock(const uint8_t* p_data, uint32_t ui32_len_B);

/**
 * @brief  Commits the open file's FAT + directory entry (file size) with f_sync.
 * @retval bool: true on success, false if no file is open or f_sync failed.
 */
bool b_SD_Card_Sync(void);

/**
 * @brief  Explicitly closes the open log file.
 */
void vd_SD_Card_CloseLogFile(void);

/**
 * @brief  Searches for next available indexed filename (000 to 999).
 *         e.g.: Prefix "session", Ext "bin" -> searches session_000.bin, session_001.bin...
 * @param  s_prefix: Base prefix of filename.
 * @param  s_extension: Extension without dot.
 * @param  s_out_filename: Buffer to store output filename.
 * @param  ui8_max_len: Maximum length of output buffer.
 * @retval bool: true if available filename found, false if limit reached.
 */
bool b_SD_Card_FindNextFilename(const char* s_prefix, const char* s_extension, char* s_out_filename, uint8_t ui8_max_len);

/**
 * @brief  Comprueba si un archivo existe en la tarjeta SD (f_stat devuelve FR_OK).
 * @param  s_filename: Nombre/ruta del archivo a comprobar.
 * @retval bool: true si el archivo existe, false si no existe o en caso de error.
 */
bool b_SD_Card_FileExists(const char* s_filename);

#endif /* SD_CARD_H_ */
