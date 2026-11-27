/**
 * @file    AMS_CAN_Task.c
 * @brief   RTOS task for CAN2 reception (receive only).
 *
 * Init (once, from CAN_Start in main.c) — vd_CAN_Task_Init():
 *   1. reset counters and shadow state
 *   2. create the RX queue (once; failure -> Error_Handler)
 *   3. bind the HAL handle to the driver
 *   4. one exact-match hardware filter per ID in s_rx_filters[]
 *   5. start CAN2 with the RX FIFO0 interrupt
 *
 * Every frame (RX):
 *   CAN2_RX0 IRQ -> HAL_CAN_RxFifo0MsgPendingCallback (main.c, USER CODE)
 *     -> vd_CAN_RxQueue_PostFromISR()   drop remote frames, copy {id, dlc, data},
 *                                       queue full = counted drop
 *   Task_CAN -> b_CAN_Task_Step()
 *     1. wait for a packet (osMessageQueueGet)
 *     2. SD log: the raw frame (LOG_SRC_CAN_INVERTER, LOG_CAN_FRAMES_ENABLE)
 *     3. e_CanRouter_Classify(id)        which node is it (pure)
 *     4. the node's handler              decode (pure parser) + publish to the Broker,
 *                                        or count the frame
 *
 * Bench simulation (FEATURE_SIM_DATA_ENABLE): vd_CAN_Task_InitNoBus() instead
 * of vd_CAN_Task_Init() (no CAN2 start), and AMS_Sim_Task posts the frames
 * with b_CAN_RxQueue_Post(). Everything after the queue is the same code.
 *
 * Single writer of the Broker domains `powertrain` (inverter) and
 * `pack_current` (IVT-S).
 */

#include "Middleware/AMS_CAN_Task.h"
#include "Middleware/AMS_DataBroker.h"
#include "Drivers_Custom/AMS_can_driver.h"
#include "Algorithms/AMS_can_router.h"
#include "Algorithms/AMS_sevcon_parser.h"
#include "Algorithms/AMS_ivt_parser.h"
#include "AMS_CanConfig.h"
#include "cmsis_os.h"
#include "AMS_log.h"                   /* AMS_LOG_ERROR (both builds) */
#include "AMS_LogConfig.h"             /* LOG_CAN_FRAMES_ENABLE */
#include "Middleware/AMS_Logger_Task.h"
#include "Algorithms/AMS_log_payloads.h"
#include <string.h>

/* --------------------------------------------------------------------------
 * PRIVATE TYPES AND DATA
 * -------------------------------------------------------------------------- */

/** One received frame as it travels ISR -> queue -> task (16 B). */
typedef struct {
    uint32_t ui32_id;                    /**< Standard (or extended) identifier */
    uint8_t  ui8_dlc;                    /**< Payload length, clamped to 8 */
    uint8_t  aui8_data[CAN_MAX_DLC];     /**< Raw payload */
} CAN_RxPacket_t;
/* The FreeRTOS heap budget (tools/memory_budget/memory_budget.py,
 * QUEUE_ITEM_SIZES_B) counts the RX queue with this size: update both. */
_Static_assert(sizeof(CAN_RxPacket_t) == 16U, "update QUEUE_ITEM_SIZES_B in tools/memory_budget");

/** One hardware filter: exact match on a standard ID. */
typedef struct {
    uint32_t ui32_id;
    uint32_t ui32_bank;
} CAN_RxFilter_t;

/* The bus map, in filter-bank order (AMS_CanConfig.h). */
static const CAN_RxFilter_t s_rx_filters[] = {
    { CAN_ID_SEVCON_TPDO1,  CAN_FILTER_BANK_TPDO1  },
    { CAN_ID_SEVCON_TPDO2,  CAN_FILTER_BANK_TPDO2  },
    { CAN_ID_SEVCON_TPDO3,  CAN_FILTER_BANK_TPDO3  },
    { CAN_ID_SEVCON_TPDO4,  CAN_FILTER_BANK_TPDO4  },
    { CAN_ID_IVT_RESULT_I,  CAN_FILTER_BANK_IVT_I  },
    { CAN_ID_IVT_RESULT_T,  CAN_FILTER_BANK_IVT_T  },
    { CAN_ID_IVT_RESULT_AS, CAN_FILTER_BANK_IVT_AS },
};

static osMessageQueueId_t s_can_rx_queue = NULL;

/* Bench counters (Live Expressions: 'AMS_CAN_Task.c'::s_rx_stats).
 * ui32_queue_drops and ui32_fifo0_overruns are written by the ISR only, the
 * rest by the task only. */
static volatile CAN_RxStats_t s_rx_stats;

/* Accumulated inverter state, owned by this task: each TPDO updates its own
 * fields, then the whole struct is published. */
static AMS_Powertrain_Data_t s_powertrain_shadow;

/* Accumulated IVT-S state (current, temperature, charge, state flags, frame
 * counters), owned by this task and published whole on every current frame. */
static AMS_PackCurrent_Data_t s_pack_current_shadow;

/* true while Broker writes keep failing: the console line is printed once
 * per failure streak, not once per frame (<= 1 Hz rule). */
static bool s_b_broker_failing = false;

/* --------------------------------------------------------------------------
 * PRIVATE FUNCTIONS
 * -------------------------------------------------------------------------- */

static bool prv_configure_filters(void)
{
    bool b_ok = true;
    for (uint32_t ui32_idx = 0U; ui32_idx < (sizeof(s_rx_filters) / sizeof(s_rx_filters[0])); ui32_idx++) {
        b_ok &= b_AMS_CAN_ConfigureFilter(s_rx_filters[ui32_idx].ui32_id, CAN_STD_ID_MASK,
                                          s_rx_filters[ui32_idx].ui32_bank);
    }
    return b_ok;
}

static void prv_count_parse_failure(CanParseResult_t e_result)
{
    if (e_result == CAN_PARSE_BAD_DLC) {
        s_rx_stats.ui32_bad_dlc++;
    } else if (e_result == CAN_PARSE_BAD_CONTENT) {
        s_rx_stats.ui32_bad_content++;
    } else {
        s_rx_stats.ui32_unknown_id++;
    }
}

static void prv_report_broker_write(bool b_ok)
{
    if (b_ok) {
        s_b_broker_failing = false;
        return;
    }
    s_rx_stats.ui32_broker_fails++;
    if (!s_b_broker_failing) {
        s_b_broker_failing = true;
        AMS_LOG_ERROR("[CAN RX] Broker write failing (counted in s_rx_stats)\r\n");
    }
}

/* SD black box: every received frame, raw (decoded on the PC). false from
 * the logger = not recording or SD stall: not our problem. */
static void prv_log_frame(const CAN_RxPacket_t *p_pkt)
{
#if LOG_CAN_FRAMES_ENABLE
    const LogPayloadCan_t log_can = LogPayload_FromCan(p_pkt->ui32_id, p_pkt->aui8_data, p_pkt->ui8_dlc);
    (void)b_Logger_WriteEvent((uint8_t)LOG_SRC_CAN_INVERTER, &log_can, (uint8_t)sizeof(log_can));
#else
    (void)p_pkt;
#endif
}

/* Counters and shadows to zero, RX queue created once. false = no queue. */
static bool prv_reset_and_create_queue(void)
{
    (void)memset((void *)&s_rx_stats, 0, sizeof(s_rx_stats));
    (void)memset(&s_powertrain_shadow, 0, sizeof(s_powertrain_shadow));
    (void)memset(&s_pack_current_shadow, 0, sizeof(s_pack_current_shadow));
    s_b_broker_failing = false;

    if (s_can_rx_queue == NULL) {
        s_can_rx_queue = osMessageQueueNew(CAN_RX_QUEUE_CAPACITY, sizeof(CAN_RxPacket_t), NULL);
    }
    return (s_can_rx_queue != NULL);
}

/* Inverter TPDO: decode into the shadow, publish the whole powertrain state. */
static void prv_handle_sevcon_pdo(const CAN_RxPacket_t *p_pkt)
{
    const CanParseResult_t e_result =
        e_SevconParser_Apply(p_pkt->ui32_id, p_pkt->aui8_data, p_pkt->ui8_dlc, &s_powertrain_shadow);
    if (e_result != CAN_PARSE_OK) {
        prv_count_parse_failure(e_result);
        return;
    }
    s_rx_stats.ui32_sevcon_pdo++;
    prv_report_broker_write(b_Broker_Update_PowertrainData(&s_powertrain_shadow));
}

/* IVT-S result: apply to the shadow; publish only on the current frame, so
 * the pack_current freshness means "the current is arriving" (T and As ride
 * along with the next current frame). */
static void prv_handle_ivt_result(const CAN_RxPacket_t *p_pkt)
{
    const CanParseResult_t e_result =
        e_IvtParser_Apply(p_pkt->ui32_id, p_pkt->aui8_data, p_pkt->ui8_dlc, &s_pack_current_shadow);
    if (e_result != CAN_PARSE_OK) {
        prv_count_parse_failure(e_result);
        return;
    }
    s_rx_stats.ui32_ivt_results++;
    if (p_pkt->ui32_id == CAN_ID_IVT_RESULT_I) {
        prv_report_broker_write(b_Broker_Update_PackCurrentData(&s_pack_current_shadow));
    }
}

/* --------------------------------------------------------------------------
 * PUBLIC IMPLEMENTATION
 * -------------------------------------------------------------------------- */

void vd_CAN_Task_Init(CAN_HandleTypeDef *phcan)
{
    if (!prv_reset_and_create_queue()) {
        Error_Handler();   /* no queue = the task could not block: never start the bus */
        return;
    }

    vd_AMS_CAN_Init(phcan);

    if (!prv_configure_filters() || !b_AMS_CAN_Start()) {
        Error_Handler();
    }
}

void vd_CAN_Task_InitNoBus(void)
{
    if (!prv_reset_and_create_queue()) {
        Error_Handler();
    }
}

bool b_CAN_RxQueue_Post(uint32_t ui32_id, const uint8_t *p_data, uint8_t ui8_dlc)
{
    if ((s_can_rx_queue == NULL) || (p_data == NULL)) {
        return false;
    }
    CAN_RxPacket_t pkt;
    (void)memset(&pkt, 0, sizeof(pkt));
    pkt.ui32_id = ui32_id;
    pkt.ui8_dlc = (ui8_dlc > CAN_MAX_DLC) ? (uint8_t)CAN_MAX_DLC : ui8_dlc;
    (void)memcpy(pkt.aui8_data, p_data, pkt.ui8_dlc);

    /* Timeout 0: never block the caller. A full queue is a counted drop. */
    if (osMessageQueuePut(s_can_rx_queue, &pkt, 0U, 0U) != osOK) {
        s_rx_stats.ui32_queue_drops++;
        return false;
    }
    return true;
}

CAN_RxStats_t CAN_GetRxStats(void)
{
    CAN_RxStats_t stats;
    (void)memcpy(&stats, (const void *)&s_rx_stats, sizeof(stats));
    return stats;
}

void vd_CAN_RxQueue_PostFromISR(CAN_RxHeaderTypeDef *rx_header, uint8_t rx_data[8])
{
    if ((s_can_rx_queue == NULL) || (rx_header == NULL) || (rx_data == NULL)) {
        return;
    }
    if (rx_header->RTR != CAN_RTR_DATA) {
        return;   /* remote request: no payload (the filters already reject these) */
    }

    CAN_RxPacket_t pkt;
    pkt.ui32_id = (rx_header->IDE == CAN_ID_STD) ? rx_header->StdId : rx_header->ExtId;
    pkt.ui8_dlc = (rx_header->DLC > CAN_MAX_DLC) ? (uint8_t)CAN_MAX_DLC : (uint8_t)rx_header->DLC;
    (void)memcpy(pkt.aui8_data, rx_data, CAN_MAX_DLC);

    /* Timeout 0: ISR-safe non-blocking put. A full queue is a counted drop. */
    if (osMessageQueuePut(s_can_rx_queue, &pkt, 0U, 0U) != osOK) {
        s_rx_stats.ui32_queue_drops++;
    }
}

void vd_CAN_CountErrorsFromISR(uint32_t ui32_hal_error_code)
{
    if ((ui32_hal_error_code & HAL_CAN_ERROR_RX_FOV0) != 0U) {
        s_rx_stats.ui32_fifo0_overruns++;
    }
}

bool b_CAN_Task_Step(uint32_t ui32_timeout_ticks)
{
    if (s_can_rx_queue == NULL) {
        return false;
    }

    /* 1. Wait for one frame */
    CAN_RxPacket_t pkt;
    if (osMessageQueueGet(s_can_rx_queue, &pkt, NULL, ui32_timeout_ticks) != osOK) {
        return false;
    }

    /* 2. SD log, 3. which node sent it, 4. its handler */
    prv_log_frame(&pkt);
    switch (e_CanRouter_Classify(pkt.ui32_id)) {
        case CAN_ROUTE_SEVCON_PDO:
            prv_handle_sevcon_pdo(&pkt);
            break;
        case CAN_ROUTE_IVT_RESULT:
            prv_handle_ivt_result(&pkt);
            break;
        default:
            s_rx_stats.ui32_unknown_id++;
            break;
    }
    return true;
}

void vd_CAN_Manager_TaskProcess(void)
{
    for (;;) {
        (void)b_CAN_Task_Step(osWaitForever);
    }
}
