/**
 * @file    AMS_bms_driver.c
 * @brief   See AMS_bms_driver.h. Moves bytes only: SPI + LTC6813 commands
 *          in, raw register codes out. Unit conversion lives in
 *          Algorithms/AMS_bms_calc.c (pure, tested).
 */
#include "Drivers_Custom/AMS_bms_driver.h"
#include "LTC6813.h"
#include "LTC681x.h"
#include "bms_hardware.h"
#include "dwt_delay.h"
#include <string.h>

/* -------------------------------------------------------------------------
 * SPI / CS / delay glue — ported from Test_4_09_2025's bms_hardware.c.
 * Private to this file; the vendor library calls these by name (weak
 * coupling via function name, not a function-pointer table — that's how
 * the vendor library itself is written, see LTC681x.c's calls to
 * spi_write_array()/spi_write_read()/wakeup_sleep()/wakeup_idle()).
 * ---------------------------------------------------------------------- */

static SPI_HandleTypeDef *s_phspi = NULL;

void cs_low(uint8_t pin) {
    (void)pin;
    HAL_GPIO_WritePin(BMS_SPI_CS_GPIO_Port, BMS_SPI_CS_Pin, GPIO_PIN_RESET);
}

void cs_high(uint8_t pin) {
    (void)pin;
    HAL_GPIO_WritePin(BMS_SPI_CS_GPIO_Port, BMS_SPI_CS_Pin, GPIO_PIN_SET);
}

void delay_u(uint16_t micro) {
    DWT_Delay(micro);
}

void delay_m(uint16_t milli) {
    HAL_Delay(milli);
}

void spi_write_array(uint8_t len, uint8_t data[]) {
    HAL_SPI_Transmit(s_phspi, data, len, 100);
}

void spi_write_read(uint8_t tx_Data[], uint8_t tx_len, uint8_t *rx_data, uint8_t rx_len) {
    HAL_SPI_Transmit(s_phspi, tx_Data, tx_len, 100);
    HAL_SPI_Receive(s_phspi, rx_data, rx_len, 100);
}

uint8_t spi_read_byte(uint8_t tx_dat) {
    (void)tx_dat;
    uint8_t data = 0;
    HAL_SPI_Receive(s_phspi, &data, 1, 100);
    return data;
}

/* -------------------------------------------------------------------------
 * LTC6813 configuration — same register values as Test_4_09_2025's
 * spi_stm32f4.c bms_init()/performMeasurements(), just without the printf
 * calls that were interleaved with them there.
 * ---------------------------------------------------------------------- */

#define BMS_ADC_CONVERSION_MODE MD_7KHZ_3KHZ

static bool s_b_refon = true;
static bool s_b_adcopt = true;
static bool s_gpiobits_a[5] = {true, true, true, true, true};
static bool s_gpiobits_b[4] = {true, true, true, true};
static uint16_t s_ui16_uv_threshold = 28000;  /* ADC code, LTC6813 comparator — separate from
                                               * BMS_CELL_UNDERVOLTAGE_mV in the Algorithms layer */
static uint16_t s_ui16_ov_threshold = 42000;
static bool s_dccbits_a[12] = {0};
static bool s_dccbits_b[7]  = {0};
static bool s_dctobits[4]   = {true, false, true, false};
static bool s_b_fdrf  = false;
static bool s_b_dtmen = true;
static bool s_psbits[2] = {false, false};

static cell_asic s_bms_ic[BMS_TOTAL_IC];

bool b_BMS_Driver_Init(SPI_HandleTypeDef *phspi)
{
    if (phspi == NULL) {
        return false;
    }
    s_phspi = phspi;

    DWT_Init();

    LTC6813_init_cfg(BMS_TOTAL_IC, s_bms_ic);
    LTC6813_init_cfgb(BMS_TOTAL_IC, s_bms_ic);

    for (uint8_t ic = 0; ic < BMS_TOTAL_IC; ic++) {
        LTC6813_set_cfgr(ic, s_bms_ic, s_b_refon, s_b_adcopt, s_gpiobits_a, s_dccbits_a, s_dctobits, s_ui16_uv_threshold, s_ui16_ov_threshold);
        LTC6813_set_cfgrb(ic, s_bms_ic, s_b_fdrf, s_b_dtmen, s_psbits, s_gpiobits_b, s_dccbits_b);
    }

    LTC6813_reset_crc_count(BMS_TOTAL_IC, s_bms_ic);
    LTC6813_init_reg_limits(BMS_TOTAL_IC, s_bms_ic);

    wakeup_sleep(BMS_TOTAL_IC);
    LTC681x_wrcfg(BMS_TOTAL_IC, s_bms_ic);
    LTC681x_wrcfgb(BMS_TOTAL_IC, s_bms_ic);

    wakeup_idle(BMS_TOTAL_IC);
    int8_t err = LTC681x_rdcfg(BMS_TOTAL_IC, s_bms_ic);
    if (err != 0) {
        return false;
    }
    err = LTC681x_rdcfgb(BMS_TOTAL_IC, s_bms_ic);
    if (err != 0) {
        return false;
    }

    return true;
}

bool b_BMS_Driver_ReadRawCodes(AMS_BmsRawCodes_t *p_raw)
{
    if ((p_raw == NULL) || (s_phspi == NULL)) {
        return false;
    }

    wakeup_sleep(BMS_TOTAL_IC);

    wakeup_idle(BMS_TOTAL_IC);
    LTC6813_wrcfg(BMS_TOTAL_IC, s_bms_ic);
    LTC6813_wrcfgb(BMS_TOTAL_IC, s_bms_ic);

    wakeup_idle(BMS_TOTAL_IC);
    LTC6813_adcv(BMS_ADC_CONVERSION_MODE, DCP_DISABLED, CELL_CH_ALL);
    LTC6813_pollAdc();
    wakeup_idle(BMS_TOTAL_IC);
    uint8_t ui8_pec_err = LTC6813_rdcv(0, BMS_TOTAL_IC, s_bms_ic);

    wakeup_idle(BMS_TOTAL_IC);
    LTC6813_adax(BMS_ADC_CONVERSION_MODE, AUX_CH_ALL);
    LTC6813_pollAdc();
    wakeup_idle(BMS_TOTAL_IC);
    ui8_pec_err |= LTC6813_rdaux(0, BMS_TOTAL_IC, s_bms_ic);

    if (ui8_pec_err != 0) {
        return false;
    }

    /* Copy only the codes in use out of the vendor's per-IC struct. */
    for (uint8_t ic = 0; ic < BMS_TOTAL_IC; ic++) {
        memcpy(p_raw->ui16_cell_codes[ic], s_bms_ic[ic].cells.c_codes, sizeof(p_raw->ui16_cell_codes[ic]));
        memcpy(p_raw->ui16_aux_codes[ic],  s_bms_ic[ic].aux.a_codes,   sizeof(p_raw->ui16_aux_codes[ic]));
    }

    return true;
}
