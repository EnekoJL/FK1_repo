/*
 * AMS_SD_driver.c
 * MicroSD driver implementation using FatFs
 */

#include "Drivers_Custom/AMS_SD_driver.h"
#include "ff.h"                        /* FatFs (kept out of the header: no FatFs type in the API) */
#include <stdio.h>
#include "AMS_log.h"                   /* AMS_LOG (Debug only) / AMS_LOG_ERROR (always) */
#include <string.h>

/* Private variables ---------------------------------------------------------*/
static FATFS s_fs;      /* Filesystem object */
static FIL s_fil;       /* Persistent file object for Logger */
static bool s_b_file_is_open = false;
static DIR s_dir;           /* Root folder listing (b_SD_Card_OpenRootDir) */
static FILINFO s_fno;       /* Static: with LFN it is ~280 B, too big for the task stack */
static bool s_b_dir_is_open = false;

/* Functions -----------------------------------------------------------------*/

bool b_SD_Card_Mount(void)
{
    FRESULT fres = f_mount(&s_fs, "", 1); /* 1 = force immediate mount */
    if (fres != FR_OK) {
        AMS_LOG_ERROR("\r\n[SD DRIVER] ERROR: Failed to mount SD card (%d)\r\n", fres);
        return false;
    }
    return true;
}

bool b_SD_Card_OpenLogFile(const char* s_filename)
{
    if (s_filename == NULL) return false;

    if (s_b_file_is_open) {
        f_close(&s_fil);
        s_b_file_is_open = false;
    }

    FRESULT fres = f_open(&s_fil, s_filename, FA_WRITE | FA_CREATE_NEW);
    if (fres == FR_OK) {
        s_b_file_is_open = true;
        AMS_LOG("\r\n[SD DRIVER] Opened %s\r\n", s_filename);
        return true;
    } else {
        AMS_LOG_ERROR("\r\n[SD DRIVER] ERROR: Failed to open/create %s (%d)\r\n", s_filename, fres);
        return false;
    }
}

bool b_SD_Card_WriteBlock(const uint8_t* p_data, uint32_t ui32_len_B)
{
    UINT ui_written = 0U;

    /* Sector-aligned file pointer keeps FatFs on its direct multi-sector path,
     * where p_data itself goes to the DMA. Misaligned = corrupted transfer. */
    if (p_data == NULL || !s_b_file_is_open || (f_tell(&s_fil) % _MIN_SS) != 0U) return false;

    FRESULT fres = f_write(&s_fil, p_data, ui32_len_B, &ui_written);
    if (fres != FR_OK || ui_written != ui32_len_B) {
        AMS_LOG_ERROR("\r\n[SD DRIVER] ERROR: Block write failure (%d, %u/%lu B)\r\n",
               fres, (unsigned)ui_written, (unsigned long)ui32_len_B);
        return false;
    }
    return true;
}

bool b_SD_Card_Sync(void)
{
    if (!s_b_file_is_open) return false;

    FRESULT fres = f_sync(&s_fil);
    if (fres != FR_OK) {
        AMS_LOG_ERROR("\r\n[SD DRIVER] ERROR: Failed to sync (f_sync) code (%d)\r\n", fres);
        return false;
    }
    return true;
}

void vd_SD_Card_CloseLogFile(void)
{
    if (s_b_file_is_open) {
        f_close(&s_fil);
        s_b_file_is_open = false;
    }
}

bool b_SD_Card_FindNextFilename(const char* s_prefix, const char* s_extension, char* s_out_filename, uint8_t ui8_max_len)
{
    if (s_prefix == NULL || s_extension == NULL || s_out_filename == NULL) return false;

    FILINFO fno;
    for (uint16_t i = 0; i < 1000; i++) {
        snprintf(s_out_filename, ui8_max_len, "%s_%03u.%s", s_prefix, i, s_extension);
        
        FRESULT fres = f_stat(s_out_filename, &fno);
        if (fres == FR_NO_FILE) {
            return true;
        }
    }
    return false;
}

bool b_SD_Card_FileExists(const char* s_filename)
{
    if (s_filename == NULL) return false;

    FILINFO fno;
    FRESULT fres = f_stat(s_filename, &fno);
    return (fres == FR_OK);
}

bool b_SD_Card_OpenRootDir(void)
{
    vd_SD_Card_CloseDir();
    FRESULT fres = f_opendir(&s_dir, "");
    if (fres != FR_OK) {
        AMS_LOG_ERROR("\r\n[SD DRIVER] ERROR: Failed to open the root folder (%d)\r\n", fres);
        return false;
    }
    s_b_dir_is_open = true;
    return true;
}

bool b_SD_Card_ReadDirEntry(SD_DirEntry_t* p_entry)
{
    if (p_entry == NULL || !s_b_dir_is_open) return false;

    FRESULT fres = f_readdir(&s_dir, &s_fno);
    if (fres != FR_OK || s_fno.fname[0] == '\0') {
        return false;   /* error or end of the folder */
    }
    (void)strncpy(p_entry->s_name, s_fno.fname, SD_DIR_NAME_MAX_B - 1U);
    p_entry->s_name[SD_DIR_NAME_MAX_B - 1U] = '\0';
    p_entry->ui32_size_B = (uint32_t)s_fno.fsize;
    p_entry->ui16_fat_date = (uint16_t)s_fno.fdate;
    p_entry->ui16_fat_time = (uint16_t)s_fno.ftime;
    p_entry->b_is_dir = ((s_fno.fattrib & AM_DIR) != 0U);
    return true;
}

void vd_SD_Card_CloseDir(void)
{
    if (s_b_dir_is_open) {
        (void)f_closedir(&s_dir);
        s_b_dir_is_open = false;
    }
}
