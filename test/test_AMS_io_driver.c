/**
 * @file    test_AMS_io_driver.c
 * @brief   Unit tests for Drivers_Custom/AMS_io_driver.c — HAL mocked via
 *          CMock on test/vendor_stubs/main.h, real debounce linked in.
 *
 *          Testing_FK1 tables (trimmed copy of AMS_GitHub): two inputs, the
 *          blue user button PA0 (active HIGH, no pull, 30 ms) and the Aux
 *          button PG14 (active LOW, pull-up, 30 ms), and six outputs,
 *          BMS_OK PG10 / CHARGE_OK PG11 (active HIGH, LOW = safe) and the
 *          Discovery LEDs LD1..LD4 PG6 / PD4 / PD5 / PK3 (active LOW).
 *          GPIOx point at the stub_GPIOx structs below (see the stub main.h).
 *          Every HAL expectation ignores the port argument and checks pin +
 *          level only (all pins differ). b_IO_VerifyConfig() reads
 *          MODER/PUPDR from those structs.
 */

#include "unity.h"
#include "mock_main.h"
#include "Drivers_Custom/AMS_io_driver.h"

TEST_SOURCE_FILE("Drivers_Custom/AMS_io_driver.c")
TEST_SOURCE_FILE("Algorithms/AMS_debounce.c")

/* The "register blocks" behind GPIOA/D/G/K (declared extern in the stub) */
GPIO_TypeDef stub_GPIOA, stub_GPIOD, stub_GPIOG, stub_GPIOK;

void setUp(void) {}
void tearDown(void) {}

static void prv_expect_write(uint16_t ui16_pin, GPIO_PinState e_level)
{
    HAL_GPIO_WritePin_Expect(NULL, ui16_pin, e_level);
    HAL_GPIO_WritePin_IgnoreArg_GPIOx();
}

/* PA0 user button: active HIGH (external pull-down), so released = RESET */
static void prv_expect_user(GPIO_PinState e_level)
{
    HAL_GPIO_ReadPin_ExpectAndReturn(NULL, USER_BUTTON_Pin, e_level);
    HAL_GPIO_ReadPin_IgnoreArg_GPIOx();
}

/* PG14 aux button: active LOW (pull-up), so released = SET */
static void prv_expect_aux(GPIO_PinState e_level)
{
    HAL_GPIO_ReadPin_ExpectAndReturn(NULL, Aux_Button_Pin, e_level);
    HAL_GPIO_ReadPin_IgnoreArg_GPIOx();
}

/* vd_IO_Init: both safety outputs LOW, the four LEDs off (HIGH), then each
 * button is read once (table order: PA0, then PG14) */
static void prv_init_with_buttons(GPIO_PinState e_user, GPIO_PinState e_aux)
{
    prv_expect_write(BMS_OK_Pin, GPIO_PIN_RESET);
    prv_expect_write(CHARGE_OK_Pin, GPIO_PIN_RESET);
    prv_expect_write(LED1_Pin, GPIO_PIN_SET);
    prv_expect_write(LED2_Pin, GPIO_PIN_SET);
    prv_expect_write(LED3_Pin, GPIO_PIN_SET);
    prv_expect_write(LED4_Pin, GPIO_PIN_SET);
    prv_expect_user(e_user);
    prv_expect_aux(e_aux);
    vd_IO_Init();
}

static void prv_process_both(GPIO_PinState e_user, GPIO_PinState e_aux, uint32_t ui32_now_ms)
{
    prv_expect_user(e_user);
    prv_expect_aux(e_aux);
    vd_IO_Process(ui32_now_ms);
}

/* Aux tests: PA0 stays released */
static void prv_init_with_aux(GPIO_PinState e_aux)
{
    prv_init_with_buttons(GPIO_PIN_RESET, e_aux);
}

static void prv_process(GPIO_PinState e_aux, uint32_t ui32_now_ms)
{
    prv_process_both(GPIO_PIN_RESET, e_aux, ui32_now_ms);
}

/* =========================================================================
 * Outputs: BMS_OK / CHARGE_OK, active HIGH
 * ========================================================================= */

void test_Init_drives_both_safety_outputs_low(void)
{
    prv_init_with_aux(GPIO_PIN_SET);   /* expectations = the assertion */
}

void test_SetActive_bms_ok_drives_high_when_active_low_when_inactive(void)
{
    prv_expect_write(BMS_OK_Pin, GPIO_PIN_SET);
    vd_IO_SetActive(IO_OUT_BMS_OK, true);
    prv_expect_write(BMS_OK_Pin, GPIO_PIN_RESET);
    vd_IO_SetActive(IO_OUT_BMS_OK, false);
}

void test_SetActive_charge_ok_is_active_high(void)
{
    prv_expect_write(CHARGE_OK_Pin, GPIO_PIN_SET);
    vd_IO_SetActive(IO_OUT_CHARGE_OK, true);
}

void test_SetActive_led_is_active_low(void)
{
    prv_expect_write(LED4_Pin, GPIO_PIN_RESET);
    vd_IO_SetActive(IO_OUT_LED_BLUE, true);
    prv_expect_write(LED4_Pin, GPIO_PIN_SET);
    vd_IO_SetActive(IO_OUT_LED_BLUE, false);
}

void test_Toggle_toggles_the_mapped_pin(void)
{
    HAL_GPIO_TogglePin_Expect(NULL, CHARGE_OK_Pin);
    HAL_GPIO_TogglePin_IgnoreArg_GPIOx();
    vd_IO_Toggle(IO_OUT_CHARGE_OK);
}

/* No expectation set: any HAL call fails the test (:fail_on_unexpected_calls) */
void test_Out_of_range_output_touches_no_pin(void)
{
    vd_IO_SetActive(IO_OUT_COUNT, true);
    vd_IO_SetActive((AMS_IO_Output_t)200, false);
    vd_IO_Toggle(IO_OUT_COUNT);
}

/* =========================================================================
 * Input: PG14 aux button, active LOW, 30 ms debounce
 * ========================================================================= */

void test_Aux_press_held_30ms_gives_exactly_one_activation_then_release(void)
{
    prv_init_with_aux(GPIO_PIN_SET);
    prv_process(GPIO_PIN_SET, 0U);

    prv_process(GPIO_PIN_RESET, 10U);                         /* pressed */
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_AUX));    /* not stable yet */
    prv_process(GPIO_PIN_RESET, 45U);                         /* stable > 30 ms */
    TEST_ASSERT_TRUE(b_IO_TakeActivated(IO_IN_BTN_AUX));
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_AUX));    /* taken once */
    TEST_ASSERT_TRUE(b_IO_IsActive(IO_IN_BTN_AUX));

    prv_process(GPIO_PIN_SET, 60U);                           /* released */
    prv_process(GPIO_PIN_SET, 95U);
    TEST_ASSERT_TRUE(b_IO_TakeDeactivated(IO_IN_BTN_AUX));
    TEST_ASSERT_FALSE(b_IO_IsActive(IO_IN_BTN_AUX));
}

void test_Bounce_shorter_than_debounce_gives_no_event(void)
{
    prv_init_with_aux(GPIO_PIN_SET);
    prv_process(GPIO_PIN_RESET, 100U);
    prv_process(GPIO_PIN_SET,   110U);
    prv_process(GPIO_PIN_RESET, 120U);
    prv_process(GPIO_PIN_SET,   200U);
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_AUX));
    TEST_ASSERT_FALSE(b_IO_IsActive(IO_IN_BTN_AUX));
}

void test_Aux_button_held_at_boot_is_not_a_press(void)
{
    prv_init_with_aux(GPIO_PIN_RESET);
    prv_process(GPIO_PIN_RESET, 0U);
    prv_process(GPIO_PIN_RESET, 100U);
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_AUX));
    TEST_ASSERT_TRUE(b_IO_IsActive(IO_IN_BTN_AUX));
}

void test_Event_waits_until_taken(void)
{
    prv_init_with_aux(GPIO_PIN_SET);
    prv_process(GPIO_PIN_RESET, 100U);
    prv_process(GPIO_PIN_RESET, 130U);
    prv_process(GPIO_PIN_RESET, 1000U);   /* consumer busy for a while */
    TEST_ASSERT_TRUE(b_IO_TakeActivated(IO_IN_BTN_AUX));
}

void test_Take_deactivated_without_release_is_false(void)
{
    prv_init_with_aux(GPIO_PIN_SET);
    prv_process(GPIO_PIN_SET, 100U);
    TEST_ASSERT_FALSE(b_IO_TakeDeactivated(IO_IN_BTN_AUX));
}

/* =========================================================================
 * Input: PA0 blue user button, active HIGH, 30 ms debounce
 * ========================================================================= */

void test_User_press_held_30ms_gives_exactly_one_activation_then_release(void)
{
    prv_init_with_buttons(GPIO_PIN_RESET, GPIO_PIN_SET);
    prv_process_both(GPIO_PIN_RESET, GPIO_PIN_SET, 0U);

    prv_process_both(GPIO_PIN_SET, GPIO_PIN_SET, 10U);         /* pressed */
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_USER));    /* not stable yet */
    prv_process_both(GPIO_PIN_SET, GPIO_PIN_SET, 45U);         /* stable > 30 ms */
    TEST_ASSERT_TRUE(b_IO_TakeActivated(IO_IN_BTN_USER));
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_USER));    /* taken once */
    TEST_ASSERT_TRUE(b_IO_IsActive(IO_IN_BTN_USER));
    TEST_ASSERT_FALSE(b_IO_IsActive(IO_IN_BTN_AUX));          /* the other button is untouched */

    prv_process_both(GPIO_PIN_RESET, GPIO_PIN_SET, 60U);       /* released */
    prv_process_both(GPIO_PIN_RESET, GPIO_PIN_SET, 95U);
    TEST_ASSERT_TRUE(b_IO_TakeDeactivated(IO_IN_BTN_USER));
    TEST_ASSERT_FALSE(b_IO_IsActive(IO_IN_BTN_USER));
}

void test_User_button_held_at_boot_is_not_a_press(void)
{
    prv_init_with_buttons(GPIO_PIN_SET, GPIO_PIN_SET);
    prv_process_both(GPIO_PIN_SET, GPIO_PIN_SET, 0U);
    prv_process_both(GPIO_PIN_SET, GPIO_PIN_SET, 100U);
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_BTN_USER));
    TEST_ASSERT_TRUE(b_IO_IsActive(IO_IN_BTN_USER));
}

void test_Both_buttons_pressed_together_give_one_event_each(void)
{
    prv_init_with_buttons(GPIO_PIN_RESET, GPIO_PIN_SET);
    prv_process_both(GPIO_PIN_SET, GPIO_PIN_RESET, 100U);
    prv_process_both(GPIO_PIN_SET, GPIO_PIN_RESET, 140U);
    TEST_ASSERT_TRUE(b_IO_TakeActivated(IO_IN_BTN_USER));
    TEST_ASSERT_TRUE(b_IO_TakeActivated(IO_IN_BTN_AUX));
}

/* No expectation set: any HAL call fails the test (:fail_on_unexpected_calls) */
void test_Out_of_range_input_touches_no_pin(void)
{
    TEST_ASSERT_FALSE(b_IO_ReadRawActive(IO_IN_COUNT));
    TEST_ASSERT_FALSE(b_IO_IsActive(IO_IN_COUNT));
    TEST_ASSERT_FALSE(b_IO_TakeActivated(IO_IN_COUNT));
    TEST_ASSERT_FALSE(b_IO_TakeDeactivated(IO_IN_COUNT));
}

/* =========================================================================
 * b_IO_VerifyConfig: tables vs. what CubeMX actually configured
 * ========================================================================= */

#define MODER_OUTPUT(pin_idx)  (1UL << (2U * (pin_idx)))   /* bits 01 */
#define PUPDR_PULLUP(pin_idx)  (1UL << (2U * (pin_idx)))   /* bits 01 */

/* Registers as MX_GPIO_Init leaves them: PG10 / PG11 output, PG14 input + pull-up,
 * PA0 input, no pull (all zero) */
static void prv_ports_as_cubemx(void)
{
    stub_GPIOA = (GPIO_TypeDef){ 0 };
    stub_GPIOD = (GPIO_TypeDef){ 0 };
    stub_GPIOG = (GPIO_TypeDef){ 0 };
    stub_GPIOK = (GPIO_TypeDef){ 0 };
    stub_GPIOG.MODER = MODER_OUTPUT(10U) | MODER_OUTPUT(11U) | MODER_OUTPUT(6U);   /* + LED1 */
    stub_GPIOG.PUPDR = PUPDR_PULLUP(14U);
    stub_GPIOD.MODER = MODER_OUTPUT(4U) | MODER_OUTPUT(5U);                         /* LED2, LED3 */
    stub_GPIOK.MODER = MODER_OUTPUT(3U);                                             /* LED4 */
}

void test_VerifyConfig_passes_when_registers_match_tables(void)
{
    prv_ports_as_cubemx();
    TEST_ASSERT_TRUE(b_IO_VerifyConfig());
}

void test_VerifyConfig_ignores_other_pins_on_the_same_port(void)
{
    prv_ports_as_cubemx();
    stub_GPIOG.MODER |= MODER_OUTPUT(12U);   /* MCU_ACTIVE (TouchGFX) */
    TEST_ASSERT_TRUE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_bms_ok_is_not_output_mode(void)
{
    prv_ports_as_cubemx();
    stub_GPIOG.MODER &= ~MODER_OUTPUT(10U);
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_a_led_is_not_output_mode(void)
{
    prv_ports_as_cubemx();
    stub_GPIOK.MODER &= ~MODER_OUTPUT(3U);
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_aux_button_is_output_mode(void)
{
    prv_ports_as_cubemx();
    stub_GPIOG.MODER |= MODER_OUTPUT(14U);
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_user_button_is_output_mode(void)
{
    prv_ports_as_cubemx();
    stub_GPIOA.MODER |= MODER_OUTPUT(0U);
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_user_button_has_a_pull_up(void)
{
    prv_ports_as_cubemx();
    stub_GPIOA.PUPDR |= PUPDR_PULLUP(0U);   /* table says NOPULL (external pull-down on B1) */
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}

void test_VerifyConfig_fails_when_aux_button_pull_up_is_missing(void)
{
    prv_ports_as_cubemx();
    stub_GPIOG.PUPDR &= ~PUPDR_PULLUP(14U);
    TEST_ASSERT_FALSE(b_IO_VerifyConfig());
}
