/**
 * @file    AMS_record_control.h
 * @brief   Decides whether the SD logger should be recording.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency. The
 *          caller (AMS_Algorithms_Task) passes in an already-debounced
 *          "button pressed" event and gets back "should record: yes/no".
 *
 *          ARMED = the rider asked for a recording (each press toggles it).
 *          It can differ from "actually recording" (b_Logger_IsRecording),
 *          e.g. when there is no SD card — the blue LED shows both.
 */
#ifndef ALGORITHMS_RECORD_CONTROL_H_
#define ALGORITHMS_RECORD_CONTROL_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    bool b_armed;   /**< Toggled by each button press. false at boot. */
} AMS_RecordCtrl_t;

/** @brief Not armed: nothing is recorded until the first press. */
void vd_RecordCtrl_Init(AMS_RecordCtrl_t *p_ctrl);

/**
 * @brief One update per task cycle.
 * @param  p_ctrl            State, updated in place.
 * @param  b_button_pressed  true once per debounced press (b_IO_TakeActivated).
 * @retval true   the logger should be recording.
 * @retval false  it should not (also for a NULL state).
 */
bool b_RecordCtrl_Update(AMS_RecordCtrl_t *p_ctrl, bool b_button_pressed);

/** @brief Armed = the rider asked for a recording (drives the blue LED). */
bool b_RecordCtrl_IsArmed(const AMS_RecordCtrl_t *p_ctrl);

#endif /* ALGORITHMS_RECORD_CONTROL_H_ */
