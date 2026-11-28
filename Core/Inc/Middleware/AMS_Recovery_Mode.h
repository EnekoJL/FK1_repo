/**
 * @file    AMS_Recovery_Mode.h
 * @brief   USB recovery mode: the board shows up on the PC as a USB drive
 *          (CN13, USB OTG FS, Mass Storage) giving raw access to the microSD.
 *
 *          Entered by holding either the onboard user button (PA0, B1) or the
 *          aux button (PG14, Aux_Button) for 3 s at power-on. Bare-metal and
 *          blocking: decided and run from main() BEFORE any FreeRTOS call,
 *          so no task, FatFs or logger can touch the card while the PC does.
 *          Left by holding PA0 or PG14 for 3 s again (system reset -> normal boot).
 *
 *          Testing_FK1: checked in main.c USER CODE SysInit, before the
 *          display is initialised; in USB mode the screen stays black and
 *          the status is on the Discovery LEDs. See README.md "USB mode" and
 *          AMS_GitHub docs/architecture/USB_Recovery_Mode.md.
 */
#ifndef MIDDLEWARE_AMS_RECOVERY_MODE_H_
#define MIDDLEWARE_AMS_RECOVERY_MODE_H_

#include <stdbool.h>

/**
 * @brief  Power-on check of PA0 / PG14. BLOCKS while a button is held (up
 *         to 3 s) with the orange LED on. Not pressed: returns false after
 *         one pin read (normal boot, no delay). Held 3 s: true. Released
 *         earlier: false.
 *         Call after MX_GPIO_Init(), before any os* call (FreeRTOS objects
 *         created before the scheduler leave BASEPRI raised and mask the
 *         USB and HAL tick interrupts).
 */
bool b_RecoveryMode_WaitForBootHold(void);

/**
 * @brief  Runs USB recovery mode. Never returns (ends with a system reset).
 *         Steps: LEDs off -> CK48 to 48 MHz
 *         (PLLSAI) -> SD card init -> USB MSC start -> loop (status LEDs,
 *         exit on a new 3 s press). Eject the drive on the PC before exiting.
 *         Call only when b_RecoveryMode_WaitForBootHold() returned true.
 */
void vd_RecoveryMode_Run(void);

#endif /* MIDDLEWARE_AMS_RECOVERY_MODE_H_ */
