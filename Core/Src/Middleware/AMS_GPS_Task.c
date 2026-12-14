/**
 * @file    AMS_GPS_Task.c
 * @brief   RTOS Task for GPS NMEA reception and parsing (115200 baud, idle-line).
 *
 *          Bound UART is passed into vd_GPS_Task_Init() from main.c — see
 *          the comment at that call site. Currently USART3 (bench test,
 *          NMEA fed over the ST-LINK USB/VCP from a PC); production on the
 *          bike is USART6. Both work unchanged here — see AMS_gps_driver.c
 *          for how the driver picks DMA vs interrupt reception per UART.
 *
 * Architecture (ISR → Queue → Task → Broker):
 * ─────────────────────────────────────────────
 *  1. Driver arms reception (DMA or IT, depending on the UART) during
 *     vd_GPS_Task_Init().
 *  2. STM32 hardware writes incoming GPS bytes into the driver's buffer.
 *  3. When the RX line goes idle (end of NMEA sentence), HAL fires
 *     HAL_UARTEx_RxEventCallback() in ISR context — owned by the driver.
 *  4. The driver calls the registered handler, vd_GPS_RxQueue_PostFromISR(),
 *     which drops bursts with no "$xxRMC" header (b_GPS_BurstContainsRmc)
 *     and otherwise copies the burst into a GPS_NmeaPacket_t and posts it to
 *     the FreeRTOS queue (timeout=0).
 *  5. The driver re-arms reception for the next sentence. If that fails, or
 *     no burst arrives for 2 s, the task aborts and re-arms it
 *     (prv_check_reception).
 *  6. vd_GPS_Manager_TaskProcess() wakes, drains the queue, parses with minmea,
 *     and calls b_Broker_Update_GPSData().
 *
 * Sentences parsed:
 *   $xxRMC only — fix validity, lat/lon, speed, course, UTC time and date.
 *   The NEO-M9N is configured to output RMC alone; anything else is dropped.
 */

#include "Middleware/AMS_GPS_Task.h"
#include "Middleware/AMS_DataBroker.h"
#include "Middleware/minmea.h"
#include "Drivers_Custom/AMS_gps_driver.h"
#include "Algorithms/AMS_gps_algorithms.h"
#include "Algorithms/AMS_log_payloads.h"
#include "Middleware/AMS_Logger_Task.h"
#include "Algorithms/AMS_log_decimator.h"
#include "AMS_LogConfig.h"             /* LOG_DIVIDER_GPS */
#include "AMS_DataStructs.h"
#include "cmsis_os.h"
#include <string.h>
#include <stdio.h>
#include "AMS_log.h"                   /* AMS_LOG (Debug only) / AMS_LOG_ERROR (always) */

/* -----------------------------------------------------------------------
 * Private types
 * ----------------------------------------------------------------------- */

#define GPS_DISCONNECT_TIMEOUT_MS  2000U

/** No burst for this long (the receiver sends 20 per second) = reception
 *  stuck or GPS silent: abort and re-arm the UART reception. */
#define GPS_RX_SILENCE_RESTART_MS  2000U

/** One slot in the RX queue — holds a complete raw NMEA burst.
 *  GPS_DMA_BUF_SIZE comes from AMS_gps_driver.h so the packet always fits
 *  whatever the driver's buffer can deliver. */
typedef struct {
    char     sentence[GPS_DMA_BUF_SIZE + 1u]; /* raw bytes + NUL terminator */
    uint16_t ui16_length;                     /* byte count */
} GPS_NmeaPacket_t;
/* The FreeRTOS heap budget (tools/memory_budget/memory_budget.py,
 * QUEUE_ITEM_SIZES_B) counts the RX queue with this size: update both. */
_Static_assert(sizeof(GPS_NmeaPacket_t) == 260U, "update QUEUE_ITEM_SIZES_B in tools/memory_budget");

/* -----------------------------------------------------------------------
 * Private state
 * ----------------------------------------------------------------------- */

/** FreeRTOS message queue: 4 sentences of GPS_NmeaPacket_t each. */
static osMessageQueueId_t s_gps_rx_queue = NULL;

/** SD log: keep 1 of every LOG_GPS_EVERY_N_RMC RMC records (0x30). */
static LogDecimator_t s_log_gps;

/** Reception watchdog (prv_check_reception): last burst count seen, when it
 *  last changed, restarts done since boot (read it with the debugger) and
 *  whether reception is lost right now (log once per loss / recovery). */
static uint32_t s_ui32_rx_bursts_seen   = 0u;
static uint32_t s_ui32_rx_last_burst_ms = 0u;
static uint32_t s_ui32_rx_restarts      = 0u;
static bool     s_b_rx_lost             = false;

/* -----------------------------------------------------------------------
 * Private helpers
 * ----------------------------------------------------------------------- */

/**
 * @brief Creates the internal FreeRTOS RX queue.
 *        Called once from vd_GPS_Task_Init() — not part of the public API.
 */
static void prv_gps_rx_queue_create(void)
{
    s_gps_rx_queue = osMessageQueueNew(4u, sizeof(GPS_NmeaPacket_t), NULL);
}

/* -----------------------------------------------------------------------
 * Public implementation
 * ----------------------------------------------------------------------- */

void vd_GPS_Task_Init(UART_HandleTypeDef *phuart)
{
    vd_LogDecim_Init(&s_log_gps, (uint16_t)LOG_DIVIDER_GPS);

    /* 1. Create RX queue before enabling the interrupt */
    prv_gps_rx_queue_create();

    /* 2. Bind driver to the HAL handle (it also enables the UART IRQ) and
     *    receive each burst in vd_GPS_RxQueue_PostFromISR (ISR context) */
    vd_AMS_GPS_Init(phuart);
    vd_AMS_GPS_RegisterRxHandler(vd_GPS_RxQueue_PostFromISR);

    /* 3. Arm the first reception (DMA or IT — see AMS_gps_driver.c) */
    if (!b_AMS_GPS_StartReceive()) {
        AMS_LOG_ERROR("[GPS] ERROR: first UART reception not armed, task will retry\r\n");
    }
    s_ui32_rx_last_burst_ms = osKernelGetTickCount();

    AMS_LOG("[GPS] Task initialized on %s @ 115200 baud (%s)\r\n",
           (phuart->Instance == USART3) ? "USART3" :
           (phuart->Instance == USART6) ? "USART6" : "USART?",
           (phuart->hdmarx != NULL) ? "DMA" : "IT");
}

void vd_GPS_RxQueue_PostFromISR(const uint8_t *p_data, uint16_t ui16_size)
{
    if (s_gps_rx_queue == NULL || p_data == NULL || ui16_size == 0u) {
        return;
    }

    /* Cheap header scan: don't spend a queue slot on bursts that carry no
     * RMC ($GNTXT at boot, or other sentences if the receiver config was
     * reset to defaults). */
    if (!b_GPS_BurstContainsRmc(p_data, ui16_size)) {
        return;
    }

    GPS_NmeaPacket_t packet;
    uint16_t copy_len = (ui16_size < GPS_DMA_BUF_SIZE)
                        ? ui16_size
                        : (uint16_t)GPS_DMA_BUF_SIZE;

    memcpy(packet.sentence, p_data, copy_len);
    packet.sentence[copy_len] = '\0';
    packet.ui16_length = copy_len;

    /* Timeout = 0: never block in ISR context. Drop the packet if queue is full. */
    osMessageQueuePut(s_gps_rx_queue, &packet, 0u, 0u);
}

/**
 * @brief Reception watchdog, every loop pass (at least every 500 ms). The
 *        driver re-arms in its ISR after each burst; if that arm call failed
 *        (b_AMS_GPS_IsReceiving() false) or no burst arrived for
 *        GPS_RX_SILENCE_RESTART_MS (a HAL state that stopped reception without
 *        an error, or GPS unplugged), abort and re-arm. Without this a failed
 *        re-arm left the GPS dead until reboot with nothing on the console.
 *        Logs once when reception is lost and once when it comes back.
 */
static void prv_check_reception(void)
{
    uint32_t ui32_now_ms = osKernelGetTickCount();
    uint32_t ui32_bursts = ui32_AMS_GPS_GetBurstCount();

    if (ui32_bursts != s_ui32_rx_bursts_seen) {
        s_ui32_rx_bursts_seen   = ui32_bursts;
        s_ui32_rx_last_burst_ms = ui32_now_ms;
        if (s_b_rx_lost && b_AMS_GPS_IsReceiving()) {
            s_b_rx_lost = false;
            AMS_LOG_ERROR("[GPS] UART reception back (%lu restarts since boot)\r\n",
                          (unsigned long)s_ui32_rx_restarts);
        }
    }

    const bool b_stopped = !b_AMS_GPS_IsReceiving();
    const bool b_silent  = (ui32_now_ms - s_ui32_rx_last_burst_ms) >= GPS_RX_SILENCE_RESTART_MS;
    if (!b_stopped && !b_silent) {
        return;
    }

    if (!s_b_rx_lost) {
        s_b_rx_lost = true;
        AMS_LOG_ERROR("[GPS] WARNING: UART reception %s, restarting it\r\n",
                      b_stopped ? "not armed" : "silent for 2 s");
    }
    s_ui32_rx_restarts++;
    (void)b_AMS_GPS_RestartReceive();
    /* Next silence check GPS_RX_SILENCE_RESTART_MS from now, not every pass. */
    s_ui32_rx_last_burst_ms = ui32_now_ms;
}

/**
 * @brief Disconnect timeout: no valid RMC for GPS_DISCONNECT_TIMEOUT_MS
 *        clears the fix and publishes it. Checked every loop pass (not only
 *        on queue timeout) so a stream of 'V' or unparseable bursts can't
 *        keep a stale fix alive.
 */
static void prv_check_fix_timeout(GPS_Data_t *p_snapshot)
{
    uint32_t ui32_now_ms = osKernelGetTickCount();

    if (p_snapshot->b_fix_valid &&
        ((ui32_now_ms - p_snapshot->ui32_last_fix_tick_ms) >= GPS_DISCONNECT_TIMEOUT_MS)) {
        *p_snapshot = GPS_ApplyTimeout(*p_snapshot, ui32_now_ms);
        b_Broker_Update_GPSData(p_snapshot);
    }
}

/**
 * @brief Periodic maintenance on queue timeout (500 ms idle, no packets):
 *        evaluates fix disconnect timeout, and if fix is already invalid,
 *        accumulates elapsed time into ui32_no_fix_duration_ms & ui32_current_no_fix_ms.
 */
static void prv_update_idle_timeout(GPS_Data_t *p_snapshot)
{
    uint32_t ui32_now_ms = osKernelGetTickCount();

    if (p_snapshot->b_fix_valid) {
        if ((ui32_now_ms - p_snapshot->ui32_last_fix_tick_ms) >= GPS_DISCONNECT_TIMEOUT_MS) {
            *p_snapshot = GPS_ApplyTimeout(*p_snapshot, ui32_now_ms);
            b_Broker_Update_GPSData(p_snapshot);
        }
    } else if (p_snapshot->ui32_last_tick_ms > 0u) {
        *p_snapshot = GPS_ApplyTimeout(*p_snapshot, ui32_now_ms);
        b_Broker_Update_GPSData(p_snapshot);
    }
}

/**
 * @brief Parses one sentence; if it is a valid RMC, applies it, publishes
 *        it to the Broker and logs it to the SD black box. Anything else is
 *        dropped (the NEO-M9N is configured to send RMC only).
 */
static void prv_publish_rmc(GPS_Data_t *p_snapshot, const char *p_sentence)
{
    if (minmea_sentence_id(p_sentence, false) != MINMEA_SENTENCE_RMC) {
        return;
    }

    struct minmea_sentence_rmc frame;
    if (!minmea_parse_rmc(&frame, p_sentence)) {
        return;
    }

    /* 'V' -> only b_fix_valid cleared; 'A' -> full update.
     * Either way publish, so consumers see the flag. */
    *p_snapshot = GPS_ApplyRmcFrame(*p_snapshot, &frame, osKernelGetTickCount());
    b_Broker_Update_GPSData(p_snapshot);

    /* SD black box: 1 of every LOG_GPS_EVERY_N_RMC parsed RMC ('A' and 'V'),
     * after the Broker write (never while holding its mutex). false =
     * logger not ready / SD stall: not our problem. */
    if (b_LogDecim_Tick(&s_log_gps)) {
        const LogPayloadGps_t log_gps = LogPayload_FromGps(p_snapshot);
        (void)b_Logger_WriteEvent(LOG_SRC_GPS_RMC, &log_gps, (uint8_t)sizeof(log_gps));
    }
}

void vd_GPS_Manager_TaskProcess(void)
{
    GPS_NmeaPacket_t packet;
    GPS_Data_t       gps_snapshot = {0};

    /* Start from the current Broker state: a 'V' frame or a timeout only
     * touches some fields, the rest must keep their last published values.
     * If this read fails (mutex timeout), gps_snapshot stays zeroed rather
     * than carrying stack garbage into the first Broker write below. */
    if (!b_Broker_Get_GPSData(&gps_snapshot)) {
        AMS_LOG_ERROR("[GPS] WARNING: initial Broker read failed, starting from zeroed state\r\n");
    }

    for (;;) {
        /* Block until a burst arrives or timeout after 500 ms */
        osStatus_t status = osMessageQueueGet(s_gps_rx_queue, &packet, NULL, 500u);
        prv_check_reception();

        if (status != osOK) {
            prv_update_idle_timeout(&gps_snapshot);
            continue;
        }

        prv_check_fix_timeout(&gps_snapshot);

        /* One burst may hold several back-to-back sentences. */
        char *cursor = packet.sentence;
        char *line;
        while ((line = p_GPS_NextSentence(&cursor)) != NULL) {
            prv_publish_rmc(&gps_snapshot, line);
        }
    }
}
