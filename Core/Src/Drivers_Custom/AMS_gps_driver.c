/**
 * @file    AMS_gps_driver.c
 * @brief   Custom GPS driver — HAL wrapper for idle-line UART reception.
 *
 *  This driver is intentionally minimal. It owns:
 *    - The HAL UART handle pointer (bound at init time)
 *    - The private receive buffer (GPS_DMA_BUF_SIZE bytes, see the header)
 *    - The UART IRQ setup (NVIC) and the HAL UART callbacks: each burst is
 *      handed to the handler the task registered, then reception is re-armed
 *
 *  Two UARTs, two reception modes — both feed the same idle-line callback:
 *    - USART6 (production, on the bike): DMA is wired for this UART in
 *      stm32f4xx_hal_msp.c, so vd_AMS_GPS_StartReceive() arms
 *      HAL_UARTEx_ReceiveToIdle_DMA(). Zero CPU load while idle.
 *    - USART3 (bench testing over the ST-LINK USB/VCP, PC as the NMEA
 *      source): this UART has no DMA stream configured — it's the shared
 *      debug console (see README.md), and CubeMX only wires DMA for
 *      USART6. HAL_UARTEx_ReceiveToIdle_DMA would dereference a NULL
 *      hdmarx here, so this driver falls back to
 *      HAL_UARTEx_ReceiveToIdle_IT() automatically whenever hdmarx is NULL.
 *      Same HAL_UARTEx_RxEventCallback() fires either way — the rest of
 *      the GPS pipeline (AMS_GPS_Task.c) doesn't know or care which mode
 *      is active.
 *
 *  main() decides which UART to bind via vd_GPS_Task_Init()'s argument —
 *  see the comment at that call site for which one is currently wired.
 *
 *  All application logic (queue, parsing, Broker update) lives in AMS_GPS_Task.c.
 *
 *  NOTE: HAL_UARTEx_RxEventCallback / HAL_UART_ErrorCallback are global HAL
 *  hooks for EVERY UART. They are defined only here; a second UART that needs
 *  them must be dispatched from these functions, not redefined elsewhere.
 */

#include "Drivers_Custom/AMS_gps_driver.h"
#include <string.h>

/* -----------------------------------------------------------------------
 * Private state
 * ----------------------------------------------------------------------- */

/** Bound HAL UART handle (set by vd_AMS_GPS_Init). */
static UART_HandleTypeDef *s_phuart = NULL;

/** Who receives each burst (set by vd_AMS_GPS_RegisterRxHandler). */
static GPS_RxHandler_t s_rx_handler = NULL;

/**
 * DMA receive buffer. HAL_UARTEx_ReceiveToIdle_DMA writes GPS bytes here
 * directly. Sized to fit a full burst of back-to-back sentences.
 */
static uint8_t s_dma_buf[GPS_DMA_BUF_SIZE];

/* -----------------------------------------------------------------------
 * Public implementation
 * ----------------------------------------------------------------------- */

void vd_AMS_GPS_Init(UART_HandleTypeDef *phuart)
{
    s_phuart = phuart;
    memset(s_dma_buf, 0, sizeof(s_dma_buf));

    /* Idle-line detection needs the UART IRQ (both DMA and IT paths). */
    if (phuart == NULL) {
        return;
    }
    if (phuart->Instance == USART3) {
        HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(USART3_IRQn);
    } else if (phuart->Instance == USART6) {
        HAL_NVIC_SetPriority(USART6_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(USART6_IRQn);
    }
}

void vd_AMS_GPS_RegisterRxHandler(GPS_RxHandler_t p_handler)
{
    s_rx_handler = p_handler;
}

void vd_AMS_GPS_StartReceive(void)
{
    if (s_phuart == NULL) {
        return;
    }

    if (s_phuart->hdmarx != NULL) {
        /* DMA path (USART6 / production): one-shot idle-line DMA reception.
         * HAL automatically enables the DMA stream and the UART idle line
         * interrupt. When the RX line goes idle or the buffer fills, HAL
         * calls HAL_UARTEx_RxEventCallback() — defined below.
         * The stream MUST be DMA_NORMAL (.ioc / stm32f4xx_hal_msp.c): in
         * DMA_CIRCULAR the callback's size is the write position in the
         * buffer, not the burst, so every burst re-sent the 1-2 previous RMC
         * from the buffer start (logged x2.7, late) and the sentence split at
         * the wrap was lost (~26 % of the epochs): rides up to 2026-12-12. */
        HAL_UARTEx_ReceiveToIdle_DMA(s_phuart, s_dma_buf, sizeof(s_dma_buf));

        /* Disable the DMA half-transfer interrupt — we only want the idle/full
         * event. Without this, the callback fires at half-buffer too, sending
         * incomplete sentences. */
        __HAL_DMA_DISABLE_IT(s_phuart->hdmarx, DMA_IT_HT);
    } else {
        /* Interrupt path (USART3 / bench test over ST-LINK VCP): this UART
         * has no DMA stream wired (see the file header comment), so use
         * byte-by-byte interrupt reception instead. HAL still detects the
         * idle line and calls the same HAL_UARTEx_RxEventCallback(). */
        HAL_UARTEx_ReceiveToIdle_IT(s_phuart, s_dma_buf, sizeof(s_dma_buf));
    }
}

/* -----------------------------------------------------------------------
 * HAL callbacks (ISR context — override the HAL weak definitions)
 * ----------------------------------------------------------------------- */

/**
 * @brief  Fires when the GPS UART's RX line goes idle (end of an NMEA burst)
 *         or the buffer is full, in both DMA and IT modes. Hands the burst
 *         to the registered handler, then re-arms reception at once.
 * @note   ISR context: no blocking calls.
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t ui16_size)
{
    if (huart == NULL || huart != s_phuart) {
        return;
    }
    if (s_rx_handler != NULL) {
        s_rx_handler(s_dma_buf, ui16_size);
    }
    vd_AMS_GPS_StartReceive();
}

/**
 * @brief  Fires on Overrun (ORE), Noise or Framing error. Without re-arming,
 *         an ORE stops GPS reception for good.
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart == NULL || huart != s_phuart) {
        return;
    }
    vd_AMS_GPS_StartReceive();
}
