/**
 * @file    AMS_io_driver.h
 * @brief   Single owner of discrete GPIO inputs and outputs.
 *
 *          Callers use LOGICAL names and "active / inactive". Port, pin and
 *          electrical polarity live ONLY in the table in AMS_io_driver.c.
 *
 *          Split of responsibilities:
 *            - CubeMX (.ioc -> MX_GPIO_Init) owns the ELECTRICAL config:
 *              mode, pull, speed, initial level, user label.
 *            - This module owns the MEANING: logical name, polarity, owner.
 *            - This module never calls HAL_GPIO_Init (two sources of truth).
 *              b_IO_VerifyConfig() checks at boot that both still agree.
 *
 *          Rules:
 *            - "Inactive" is the safe state. vd_IO_Init() drives all outputs
 *              inactive.
 *            - Every output has exactly ONE owner (noted per enum value).
 *            - No HAL_GPIO_* calls in Middleware/ or Algorithms/: add a row
 *              here instead.
 *
 *          NOT managed here, on purpose:
 *            - BMS_SPI_CS (PH6): chip-select belongs to its bus driver
 *              (AMS_bms_driver.c, called inside timed SPI sequences).
 *            - uSD_Detect (PG2): read by the FatFs BSP (generated code).
 *            - SDIO/FMC/QSPI/USB/SAI/UART/CAN/SPI pins: CubeMX peripherals.
 *            - The red LED write in vApplicationStackOverflowHook (freertos.c):
 *              the hook must not trust any module state.
 *
 *          See docs/architecture/IO_Driver.md.
 */
#ifndef DRIVERS_CUSTOM_AMS_IO_DRIVER_H_
#define DRIVERS_CUSTOM_AMS_IO_DRIVER_H_

#include <stdint.h>
#include <stdbool.h>

/** Discrete inputs. One row each in IO_INPUT_TABLE.
 *  Testing_FK1: the two buttons (no contactor inputs). Both do the same:
 *  short = next dashboard page, held 1 s = SD recording on/off. */
typedef enum {
    IO_IN_BTN_USER = 0,   /**< PA0 blue user button B1 (USER_BUTTON), active HIGH.
                           *   Consumer: AMS_Algorithms_Task. */
    IO_IN_BTN_AUX,        /**< PG14 auxiliary button (Aux_Button), active LOW, internal pull-up.
                           *   Consumer: AMS_Algorithms_Task. */
    IO_IN_COUNT
} AMS_IO_Input_t;

/** Discrete outputs. One row each in IO_OUTPUT_TABLE. Inactive == safe.
 *  Testing_FK1: the BMS safety outputs and the 4 Discovery LEDs, which only
 *  the USB mode drives (Middleware/AMS_Recovery_Mode.c; no LED manager). */
typedef enum {
    IO_OUT_BMS_OK = 0,    /**< PG10 BMS_OK safety signal, active HIGH = everything OK.
                           *   Inactive (LOW) = fault / safety loop open. Owner: AMS_BMS_Task
                           *   (decision: Algorithms/AMS_bms_safety_output.c). */
    IO_OUT_CHARGE_OK,     /**< PG11 CHARGE_OK, active HIGH = charging allowed. Same level as
                           *   BMS_OK (as in ProgramaAlcaniz_2025). Owner: AMS_BMS_Task. */
    IO_OUT_LED_GREEN,     /**< PG6  LD1, active LOW. USB mode: PC configured the drive. */
    IO_OUT_LED_ORANGE,    /**< PD4  LD2, active LOW. USB mode: boot hold / SD activity. */
    IO_OUT_LED_RED,       /**< PD5  LD3, active LOW. USB mode: no card / SD or clock error. */
    IO_OUT_LED_BLUE,      /**< PK3  LD4, active LOW. USB mode: blinking = in USB mode. */
    IO_OUT_COUNT
} AMS_IO_Output_t;

/**
 * @brief Drives every output to its inactive (safe) level and seeds every
 *        input's debounce with its current level (no edge at boot: a button
 *        held at power-up is not a press). Call once from main(), after
 *        MX_GPIO_Init() and before any task starts.
 */
void vd_IO_Init(void);

/**
 * @brief Checks the tables against the real pin configuration left by
 *        MX_GPIO_Init(): every output in general-purpose output mode, every
 *        input in input mode with the expected pull. Catches a pin changed in
 *        CubeMX without updating the table (e.g. a missing pull-up).
 * @retval true  all rows match.
 * @retval false at least one row doesn't — see docs/architecture/IO_Driver.md.
 */
bool b_IO_VerifyConfig(void);

/**
 * @brief Samples and debounces every input, latching pressed/released
 *        events. Exactly ONE caller: AMS_Algorithms_Task, every ~10 ms.
 * @param ui32_now_ms Current tick (1 kHz), e.g. osKernelGetTickCount().
 */
void vd_IO_Process(uint32_t ui32_now_ms);

/** @brief Debounced level (true = active). Any task or ISR. */
bool b_IO_IsActive(AMS_IO_Input_t e_input);

/**
 * @brief true once per debounced activation (button: "pressed"), then
 *        cleared. The event waits until someone takes it. Task only.
 */
bool b_IO_TakeActivated(AMS_IO_Input_t e_input);

/** @brief Same as b_IO_TakeActivated() for deactivation ("released"). Task only. */
bool b_IO_TakeDeactivated(AMS_IO_Input_t e_input);

/** @brief Raw (undebounced) level, polarity applied. Prefer b_IO_IsActive(). */
bool b_IO_ReadRawActive(AMS_IO_Input_t e_input);

/**
 * @brief Sets an output active or inactive. A single atomic register write:
 *        safe from any task or ISR. Out-of-range values are ignored.
 */
void vd_IO_SetActive(AMS_IO_Output_t e_output, bool b_active);

/**
 * @brief Toggles an output. Read-modify-write: call it ONLY from that
 *        output's owner. Out-of-range values are ignored.
 */
void vd_IO_Toggle(AMS_IO_Output_t e_output);

#endif /* DRIVERS_CUSTOM_AMS_IO_DRIVER_H_ */
