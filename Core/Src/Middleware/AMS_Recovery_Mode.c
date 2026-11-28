/**
 * @file    AMS_Recovery_Mode.c
 * @brief   See AMS_Recovery_Mode.h. HAL/USB glue only: every decision
 *          (boot hold, exit hold, LED pattern) is pure and tested in
 *          Algorithms/AMS_recovery.c; raw SD access is
 *          Drivers_Custom/AMS_sd_block.c.
 *
 * Testing_FK1: copied from AMS_GitHub (isabellenhute_can) and adapted.
 * main.c runs the boot check in USER CODE SysInit, right after
 * MX_GPIO_Init() and BEFORE DSI / LTDC / FMC / QSPI / TouchGFX: in USB mode
 * the display is never initialised (LCD_RST stays LOW, screen black) and
 * PLLSAI, which normally clocks the LTDC, is free for the USB.
 *
 * Clocks. Normal mode is untouched: SYSCLK 180 MHz, CK48 = PLLQ = 45 MHz,
 * SDIO_CK = 45 / (ClockDiv 4 + 2) = 7.5 MHz. USB needs exactly 48 MHz, and
 * USB and SDIO share CK48, so only in this mode CK48 is moved to PLLSAI P
 * (HSE 8 MHz / PLLM 8 * PLLSAIN 192 / PLLSAIP 4 = 48 MHz; AMS uses PLLM 4
 * and P 8). With the unchanged ClockDiv 4 the SD card then runs at
 * 48 / 6 = 8.0 MHz here (card identification at 48 / 120 = 400 kHz).
 *
 * Interrupt priorities. The MSC class calls the SD driver from the OTG_FS
 * interrupt (priority 5), and the SD driver times out with HAL_GetTick().
 * The HAL tick here is TIM6 at priority 4 (.ioc), already above OTG_FS, so
 * (unlike AMS, TIM7 at 15) nothing has to be raised.
 *
 * PB2 (OTG_FS1_PowerSwitchOn, STMPS2151, active high) stays LOW as
 * MX_GPIO_Init left it: the board never drives 5 V onto CN13's VBUS.
 * BMS_OK / CHARGE_OK stay LOW (safe) the whole time: the bike can't drive.
 */

#include "Middleware/AMS_Recovery_Mode.h"
#include "Algorithms/AMS_recovery.h"
#include "Drivers_Custom/AMS_io_driver.h"
#include "Drivers_Custom/AMS_sd_block.h"
#include "usb_device.h"
#include "usbd_def.h"
#include "main.h"

/* Defined in USB_DEVICE/App/usb_device.c (CubeMX), not exported by its header */
extern USBD_HandleTypeDef hUsbDeviceFS;

#define RECOVERY_LOOP_PERIOD_MS     50u    /* LED refresh / exit button sampling */

/* CK48 = HSE 8 MHz / PLLM 8 * PLLSAIN 192 / PLLSAIP 4 = 48.000 MHz.
 * The ONLY place that configures PLLSAI: HAL_RCCEx_PeriphCLKConfig() turns
 * PLLSAI off and on again, so it must run once, before the SD card is
 * initialised. usbd_conf.c (HAL_PCD_MspInit, USER CODE) only re-selects the
 * CK48 mux, which the generated code sets back to PLLQ. */
#define RECOVERY_PLLSAI_N            192u
#define RECOVERY_PLLSAI_P            RCC_PLLSAIP_DIV4

/* ---- Steps of vd_RecoveryMode_Run(), in order ---------------------------- */

/** CK48 (USB and SDIO) from PLLQ 45 MHz to PLLSAI P 48 MHz. From here the SD
 *  card runs at 48 / (ClockDiv 4 + 2) = 8 MHz. */
static bool prv_switch_clk48_to_pllsai_48mhz(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    clk.PeriphClockSelection = RCC_PERIPHCLK_CLK48;
    clk.Clk48ClockSelection  = RCC_CLK48CLKSOURCE_PLLSAIP;
    clk.PLLSAI.PLLSAIN       = RECOVERY_PLLSAI_N;
    clk.PLLSAI.PLLSAIP       = RECOVERY_PLLSAI_P;
    return HAL_RCCEx_PeriphCLKConfig(&clk) == HAL_OK;
}

/** No card yet is fine: STORAGE_IsReady_FS retries when one is inserted. */
static void prv_init_sd_card_if_inserted(void)
{
    (void)b_SdBlock_InitIfInserted();
}

/** USB Mass Storage on CN13. MX_USB_DEVICE_Init() is a no-op unless allowed
 *  first (guard in usb_device.c, so the call CubeMX puts in StartDefaultTask
 *  does nothing in a normal boot). */
static void prv_start_usb_msc(void)
{
    vd_USB_Device_AllowInit();
    MX_USB_DEVICE_Init();
}

static void prv_set_leds(const AMS_RecoveryLeds_t *p_leds)
{
    vd_IO_SetActive(IO_OUT_LED_BLUE,   p_leds->b_blue);
    vd_IO_SetActive(IO_OUT_LED_GREEN,  p_leds->b_green);
    vd_IO_SetActive(IO_OUT_LED_ORANGE, p_leds->b_orange);
    vd_IO_SetActive(IO_OUT_LED_RED,    p_leds->b_red);
}

/** Pressed if either the onboard blue button (PA0) or the aux button (PG14) is. */
static bool prv_recovery_button_is_active(void)
{
    return b_IO_ReadRawActive(IO_IN_BTN_USER) || b_IO_ReadRawActive(IO_IN_BTN_AUX);
}

/** LEDs: blue blink = in recovery, green = USB configured by the PC,
 *  orange = SD activity since the last pass, red = clock or SD error. */
static void prv_show_status_on_leds(bool b_clock_ok, uint32_t *p_last_transfers, uint32_t ui32_now_ms)
{
    const uint32_t ui32_transfers = ui32_SdBlock_GetTransferCount();
    const AMS_RecoveryLeds_t leds = RecoveryLeds_FromStatus(
        hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED,
        ui32_transfers != *p_last_transfers,
        !b_clock_ok || !b_SdBlock_IsHealthy(),
        ui32_now_ms);
    *p_last_transfers = ui32_transfers;
    prv_set_leds(&leds);
}

/** Exit: a NEW 3 s press (the boot press is ignored) resets to a normal boot.
 *  Eject the drive on the PC first: a reset during a PC write can leave the
 *  FAT inconsistent (Windows then offers to repair it). */
static void prv_reset_if_exit_hold(AMS_HoldDetector_t *p_exit_hold, uint32_t ui32_now_ms)
{
    if (b_HoldDetector_Update(p_exit_hold, prv_recovery_button_is_active(), ui32_now_ms)) {
        NVIC_SystemReset();
    }
}

/** LED status + exit check every RECOVERY_LOOP_PERIOD_MS. Never returns. */
static void prv_run_status_loop(bool b_clock_ok)
{
    AMS_HoldDetector_t exit_hold;
    vd_HoldDetector_Init(&exit_hold, RECOVERY_HOLD_MS, true);
    uint32_t ui32_last_transfers = ui32_SdBlock_GetTransferCount();

    for (;;) {
        const uint32_t ui32_now_ms = HAL_GetTick();
        prv_show_status_on_leds(b_clock_ok, &ui32_last_transfers, ui32_now_ms);
        prv_reset_if_exit_hold(&exit_hold, ui32_now_ms);
        HAL_Delay(RECOVERY_LOOP_PERIOD_MS);
    }
}

/* ---- Public API ----------------------------------------------------------- */

bool b_RecoveryMode_WaitForBootHold(void)
{
    AMS_HoldDetector_t hold;
    vd_HoldDetector_Init(&hold, RECOVERY_HOLD_MS, false);

    for (;;) {
        switch (e_Recovery_BootStep(&hold, prv_recovery_button_is_active(), HAL_GetTick())) {
            case RECOVERY_BOOT_ENTER:
                return true;
            case RECOVERY_BOOT_NORMAL:
                /* Only reached with the LED on if the button was pressed
                 * first; vd_IO_Init() in the normal boot turns it off. */
                return false;
            case RECOVERY_BOOT_WAIT:
            default:
                vd_IO_SetActive(IO_OUT_LED_ORANGE, true);   /* "keep holding" */
                HAL_Delay(RECOVERY_SAMPLE_PERIOD_MS);
                break;
        }
    }
}

void vd_RecoveryMode_Run(void)
{
    vd_IO_Init();                                   /* all LEDs off, BMS_OK LOW */
    const bool b_clock_ok = prv_switch_clk48_to_pllsai_48mhz();
    if (b_clock_ok) {
        prv_init_sd_card_if_inserted();
        prv_start_usb_msc();
    }
    prv_run_status_loop(b_clock_ok);                /* never returns */
}
