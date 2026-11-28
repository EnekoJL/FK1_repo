/**
 * @file    AMS_recovery.h
 * @brief   Decisions for USB recovery mode: enter at boot, exit, status LEDs.
 *
 *          Pure domain logic — zero HAL/RTOS dependency, unit-tested on a
 *          host. The caller (Middleware/AMS_Recovery_Mode.c) samples the
 *          button and the tick and passes them in.
 *
 *          Enter: the aux button (PG14) must be held continuously for
 *          RECOVERY_HOLD_MS from power-on. The first "released" sample means
 *          normal boot right away, so a normal boot costs one pin read.
 *          Exit: inside recovery, a NEW press held RECOVERY_HOLD_MS. The
 *          detector ignores the press that is still held from boot.
 */
#ifndef ALGORITHMS_RECOVERY_H_
#define ALGORITHMS_RECOVERY_H_

#include <stdint.h>
#include <stdbool.h>

/** How long the button must stay pressed to enter or leave recovery. */
#define RECOVERY_HOLD_MS          3000u
/** Sampling period of the boot check (HAL_Delay between samples). */
#define RECOVERY_SAMPLE_PERIOD_MS   10u
/** Blue LED half-period while in recovery ("not in race mode"). */
#define RECOVERY_BLINK_HALF_MS     500u

/** Fires once when a press has lasted ui32_hold_ms. */
typedef struct {
    uint32_t ui32_hold_ms;
    uint32_t ui32_press_start_ms;
    bool     b_pressed;   /**< pressed in the last sample (and armed) */
    bool     b_fired;     /**< already fired for the current press */
    bool     b_armed;     /**< false until a release is seen, if required */
} AMS_HoldDetector_t;

/**
 * @brief  Resets the detector.
 * @param  ui32_hold_ms        Press length that fires.
 * @param  b_require_release   true = a press already held now does not count;
 *                             the button must be released first (exit check).
 */
void vd_HoldDetector_Init(AMS_HoldDetector_t *p_det, uint32_t ui32_hold_ms, bool b_require_release);

/**
 * @brief  One sample. Tick wrap-around safe.
 * @retval true once per press, when it has lasted ui32_hold_ms. false
 *         otherwise (also for NULL).
 */
bool b_HoldDetector_Update(AMS_HoldDetector_t *p_det, bool b_pressed, uint32_t ui32_now_ms);

typedef enum {
    RECOVERY_BOOT_WAIT = 0,   /**< still held, keep sampling */
    RECOVERY_BOOT_ENTER,      /**< held RECOVERY_HOLD_MS: enter recovery */
    RECOVERY_BOOT_NORMAL      /**< released (or never pressed): normal boot */
} AMS_RecoveryBoot_t;

/**
 * @brief  One step of the power-on check. Call vd_HoldDetector_Init(p, RECOVERY_HOLD_MS,
 *         false) first, then once per sample until it stops returning WAIT.
 */
AMS_RecoveryBoot_t e_Recovery_BootStep(AMS_HoldDetector_t *p_det, bool b_pressed, uint32_t ui32_now_ms);

/** LED states in recovery mode (true = on). */
typedef struct {
    bool b_blue;     /**< slow blink: "in recovery", always */
    bool b_green;    /**< on: the PC has configured the USB device */
    bool b_orange;   /**< on: a block was read or written since the last update */
    bool b_red;      /**< on: SD card error (init failed or read/write failed) */
} AMS_RecoveryLeds_t;

/**
 * @brief  Status inputs -> LED states.
 * @param  b_usb_configured  USB enumerated and configured by the host.
 * @param  b_activity        Transfer count changed since the last call.
 * @param  b_sd_error        Card missing/failed, or a read/write failed.
 * @param  ui32_now_ms       Tick, drives the blue blink.
 */
AMS_RecoveryLeds_t RecoveryLeds_FromStatus(bool b_usb_configured, bool b_activity,
                                           bool b_sd_error, uint32_t ui32_now_ms);

#endif /* ALGORITHMS_RECOVERY_H_ */
