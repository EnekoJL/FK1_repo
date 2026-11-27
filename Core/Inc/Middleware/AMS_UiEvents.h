/**
 * @file    AMS_UiEvents.h
 * @brief   Rider-input events from the firmware to the TouchGFX dashboard
 *          (Testing_FK1, new module).
 *
 *          Written by AMS_Algorithms_Task (blue PA0 / Aux PG14 buttons), read by the GUI
 *          task (gui/model/Model.cpp). Display-only data: nothing here can
 *          command the vehicle (MotoStudent B.10.2.1).
 *
 *          Next page: a free-running counter. The GUI keeps the last value it
 *          saw; every increment is one short press = one page forward. A
 *          32-bit aligned load/store is atomic on the Cortex-M4, so no lock.
 */
#ifndef MIDDLEWARE_AMS_UI_EVENTS_H_
#define MIDDLEWARE_AMS_UI_EVENTS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/** @brief One short press of PA0 or PG14: dashboard goes one page forward. */
void vd_UiEvents_PostNextPage(void);

/** @brief Short presses since boot (wraps). Compare with the last value seen. */
uint32_t ui32_UiEvents_GetNextPageCount(void);

/** @brief Rider asked for an SD recording (long press toggles it). */
void vd_UiEvents_SetRecordArmed(bool b_armed);

/** @brief true = recording requested (may still be waiting for an SD card). */
bool b_UiEvents_IsRecordArmed(void);

#ifdef __cplusplus
}
#endif

#endif /* MIDDLEWARE_AMS_UI_EVENTS_H_ */
