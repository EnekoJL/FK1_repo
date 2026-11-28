/**
 * @file    AMS_io_driver.c
 * @brief   Single owner of discrete GPIO inputs and outputs. See AMS_io_driver.h.
 */
#include "Drivers_Custom/AMS_io_driver.h"
#include "Algorithms/AMS_debounce.h"
#include "main.h"   /* HAL_GPIO_*, CubeMX user labels (USER_BUTTON_Pin, Aux_Button_Pin, BMS_OK_Pin, ...) */
#include "FreeRTOS.h"
#include "task.h"
#include <stddef.h>

#define IO_MODER_INPUT   0U  /* MODER bits 00 = input */
#define IO_MODER_OUTPUT  1U  /* MODER bits 01 = general-purpose output */

typedef struct {
    GPIO_TypeDef *p_port;
    uint16_t      ui16_pin;
    bool          b_active_high;
    uint32_t      ui32_expected_pull;  /* GPIO_NOPULL / GPIO_PULLUP / GPIO_PULLDOWN (= PUPDR bits) */
    uint16_t      ui16_debounce_ms;
} AMS_IO_InputCfg_t;

typedef struct {
    GPIO_TypeDef *p_port;
    uint16_t      ui16_pin;
    bool          b_active_high;
} AMS_IO_OutputCfg_t;

/* THE pin tables. Port/pin come ONLY from CubeMX user labels (main.h), so
 * renaming or deleting a label in CubeMX breaks the build here, on purpose. */
static const AMS_IO_InputCfg_t IO_INPUT_TABLE[IO_IN_COUNT] = {
    /* B1 has an external pull-down on the Discovery board, hence NOPULL */
    [IO_IN_BTN_USER] = { USER_BUTTON_GPIO_Port, USER_BUTTON_Pin, true, GPIO_NOPULL, 30U },
    /* Button to GND, internal pull-up: pressed = LOW */
    [IO_IN_BTN_AUX]  = { Aux_Button_GPIO_Port, Aux_Button_Pin, false, GPIO_PULLUP, 30U },
};

static const AMS_IO_OutputCfg_t IO_OUTPUT_TABLE[IO_OUT_COUNT] = {
    /* Safety outputs: HIGH = OK. Inactive (LOW) is the safe state. */
    [IO_OUT_BMS_OK]     = { BMS_OK_GPIO_Port,    BMS_OK_Pin,    true },
    [IO_OUT_CHARGE_OK]  = { CHARGE_OK_GPIO_Port, CHARGE_OK_Pin, true },
    /* Discovery LEDs LD1..LD4: lit when the pin is LOW */
    [IO_OUT_LED_GREEN]  = { LED1_GPIO_Port, LED1_Pin, false },
    [IO_OUT_LED_ORANGE] = { LED2_GPIO_Port, LED2_Pin, false },
    [IO_OUT_LED_RED]    = { LED3_GPIO_Port, LED3_Pin, false },
    [IO_OUT_LED_BLUE]   = { LED4_GPIO_Port, LED4_Pin, false },
};

typedef struct {
    AMS_DebounceState_t debounce;
    bool                b_activated_pending;
    bool                b_deactivated_pending;
} AMS_IO_InputState_t;

/* Written only by vd_IO_Process() (single caller) and the Take functions,
 * which clear a flag inside a critical section. */
static AMS_IO_InputState_t s_input_states[IO_IN_COUNT];

static bool prv_b_pin_mode_is(const GPIO_TypeDef *p_port, uint16_t ui16_pin, uint32_t ui32_mode)
{
    const uint32_t ui32_pin_idx = (uint32_t)__builtin_ctz(ui16_pin);
    return ((p_port->MODER >> (2U * ui32_pin_idx)) & 0x3U) == ui32_mode;
}

static bool prv_b_pin_pull_is(const GPIO_TypeDef *p_port, uint16_t ui16_pin, uint32_t ui32_pull)
{
    const uint32_t ui32_pin_idx = (uint32_t)__builtin_ctz(ui16_pin);
    return ((p_port->PUPDR >> (2U * ui32_pin_idx)) & 0x3U) == ui32_pull;
}

static bool prv_take_flag(bool *p_flag)
{
    taskENTER_CRITICAL();
    const bool b_pending = *p_flag;
    *p_flag = false;
    taskEXIT_CRITICAL();
    return b_pending;
}

void vd_IO_Init(void)
{
    for (uint8_t ui8_idx = 0U; ui8_idx < (uint8_t)IO_OUT_COUNT; ui8_idx++) {
        vd_IO_SetActive((AMS_IO_Output_t)ui8_idx, false);
    }
    for (uint8_t ui8_idx = 0U; ui8_idx < (uint8_t)IO_IN_COUNT; ui8_idx++) {
        vd_Debounce_Init(&s_input_states[ui8_idx].debounce,
                         b_IO_ReadRawActive((AMS_IO_Input_t)ui8_idx), 0U);
        s_input_states[ui8_idx].b_activated_pending   = false;
        s_input_states[ui8_idx].b_deactivated_pending = false;
    }
}

bool b_IO_VerifyConfig(void)
{
    bool b_all_ok = true;

    /* A missing designated-initializer row leaves a NULL port / zero pin */
    for (uint8_t ui8_idx = 0U; ui8_idx < (uint8_t)IO_OUT_COUNT; ui8_idx++) {
        const AMS_IO_OutputCfg_t *p_cfg = &IO_OUTPUT_TABLE[ui8_idx];
        if ((p_cfg->p_port == NULL) || (p_cfg->ui16_pin == 0U) ||
            !prv_b_pin_mode_is(p_cfg->p_port, p_cfg->ui16_pin, IO_MODER_OUTPUT)) {
            b_all_ok = false;
        }
    }
    for (uint8_t ui8_idx = 0U; ui8_idx < (uint8_t)IO_IN_COUNT; ui8_idx++) {
        const AMS_IO_InputCfg_t *p_cfg = &IO_INPUT_TABLE[ui8_idx];
        if ((p_cfg->p_port == NULL) || (p_cfg->ui16_pin == 0U) ||
            !prv_b_pin_mode_is(p_cfg->p_port, p_cfg->ui16_pin, IO_MODER_INPUT) ||
            !prv_b_pin_pull_is(p_cfg->p_port, p_cfg->ui16_pin, p_cfg->ui32_expected_pull)) {
            b_all_ok = false;
        }
    }
    return b_all_ok;
}

void vd_IO_Process(uint32_t ui32_now_ms)
{
    for (uint8_t ui8_idx = 0U; ui8_idx < (uint8_t)IO_IN_COUNT; ui8_idx++) {
        AMS_IO_InputState_t *p_state = &s_input_states[ui8_idx];
        const AMS_DebounceEdge_t e_edge =
            e_Debounce_Update(&p_state->debounce, b_IO_ReadRawActive((AMS_IO_Input_t)ui8_idx),
                              ui32_now_ms, IO_INPUT_TABLE[ui8_idx].ui16_debounce_ms);

        if (e_edge == DEBOUNCE_EDGE_NONE) {
            continue;
        }
        taskENTER_CRITICAL();
        if (e_edge == DEBOUNCE_EDGE_ACTIVATED) {
            p_state->b_activated_pending = true;
        } else {
            p_state->b_deactivated_pending = true;
        }
        taskEXIT_CRITICAL();
    }
}

bool b_IO_IsActive(AMS_IO_Input_t e_input)
{
    if ((uint32_t)e_input >= (uint32_t)IO_IN_COUNT) {
        return false;
    }
    return s_input_states[e_input].debounce.b_stable_active;
}

bool b_IO_TakeActivated(AMS_IO_Input_t e_input)
{
    if ((uint32_t)e_input >= (uint32_t)IO_IN_COUNT) {
        return false;
    }
    return prv_take_flag(&s_input_states[e_input].b_activated_pending);
}

bool b_IO_TakeDeactivated(AMS_IO_Input_t e_input)
{
    if ((uint32_t)e_input >= (uint32_t)IO_IN_COUNT) {
        return false;
    }
    return prv_take_flag(&s_input_states[e_input].b_deactivated_pending);
}

bool b_IO_ReadRawActive(AMS_IO_Input_t e_input)
{
    if ((uint32_t)e_input >= (uint32_t)IO_IN_COUNT) {
        return false;
    }
    const AMS_IO_InputCfg_t *p_cfg = &IO_INPUT_TABLE[e_input];
    const bool b_level_high = (HAL_GPIO_ReadPin(p_cfg->p_port, p_cfg->ui16_pin) == GPIO_PIN_SET);
    return (b_level_high == p_cfg->b_active_high);
}

void vd_IO_SetActive(AMS_IO_Output_t e_output, bool b_active)
{
    if ((uint32_t)e_output >= (uint32_t)IO_OUT_COUNT) {
        return;
    }
    const AMS_IO_OutputCfg_t *p_cfg = &IO_OUTPUT_TABLE[e_output];
    const bool b_level_high = (b_active == p_cfg->b_active_high);
    HAL_GPIO_WritePin(p_cfg->p_port, p_cfg->ui16_pin, b_level_high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void vd_IO_Toggle(AMS_IO_Output_t e_output)
{
    if ((uint32_t)e_output >= (uint32_t)IO_OUT_COUNT) {
        return;
    }
    HAL_GPIO_TogglePin(IO_OUTPUT_TABLE[e_output].p_port, IO_OUTPUT_TABLE[e_output].ui16_pin);
}
