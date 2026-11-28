/**
 * @file    AMS_Sim_Task.h
 * @brief   BENCH ONLY: simulated data source (FEATURE_SIM_DATA_ENABLE 1,
 *          AMS_task_config.h). NEVER on the bike.
 *
 *          Replaces the ADC, GPS and BMS tasks (they do not run in this mode,
 *          so this task is the only writer of their Broker domains) and the
 *          CAN bus (it posts the frames into the real CAN task queue) with a
 *          simulated session (Algorithms/AMS_sim_lap.c), at the rates the
 *          real producers have:
 *            - CAN: Sevcon TPDO1..4 + IVT-S current   every 20 ms (50 Hz)
 *                   IVT-S charge (As)                 every 100 ms
 *                   IVT-S temperature                 every 1 s
 *            - GPS domain + SD record 0x30            every 100 ms (10 Hz)
 *            - ADC + vehicle domains + SD record 0x20 every 250 ms (ADC1_UPDATE_HZ)
 *            - BMS domain + SD record 0x40            every 100 ms (BMS_TASK_PERIOD_MS)
 *          SD records follow the AMS_LogConfig.h rates, as in the real tasks.
 *
 *          Everything downstream is the real code: CAN task (parsers, CAN SD
 *          record), Broker, Algorithms task, SD logger, dashboard.
 *          Adapted copy of AMS_GitHub's AMS_Sim_Task (removed there in 5fc9c43).
 *
 *          Live Expressions: 'AMS_Sim_Task.c'::s_sim.
 */
#ifndef MIDDLEWARE_AMS_SIM_TASK_H_
#define MIDDLEWARE_AMS_SIM_TASK_H_

#include <stdint.h>
#include "AMS_DataTypes.h"
#include "Algorithms/AMS_sim_lap.h"

#define SIM_TASK_PERIOD_MS   10u                                          /**< one simulation step */
#define SIM_CAN_EVERY_N       2u                                          /**< 20 ms: TPDO1..4 + IVT-S I */
#define SIM_IVT_AS_EVERY_N   10u                                          /**< 100 ms */
#define SIM_IVT_T_EVERY_N   100u                                          /**< 1 s */
#define SIM_GPS_EVERY_N      10u                                          /**< 100 ms (10 Hz) */
#define SIM_ADC_EVERY_N      ((1000u / ADC1_UPDATE_HZ) / SIM_TASK_PERIOD_MS)  /**< 250 ms, like ADC1 */
#define SIM_BMS_EVERY_N      (BMS_TASK_PERIOD_MS / SIM_TASK_PERIOD_MS)        /**< 100 ms, like the BMS task */

_Static_assert(((1000u / ADC1_UPDATE_HZ) % SIM_TASK_PERIOD_MS) == 0u, "ADC period must be whole sim steps");
_Static_assert((BMS_TASK_PERIOD_MS % SIM_TASK_PERIOD_MS) == 0u, "BMS period must be whole sim steps");

/** State watched on the bench. */
typedef struct {
    SimLapState_t lap;              /**< simulated session */
    uint32_t      ui32_cycles;      /**< steps since init  */
    uint32_t      ui32_last_ms;     /**< tick of the last step */
    uint32_t      ui32_can_frames;  /**< frames posted to the CAN queue */
    uint32_t      ui32_can_drops;   /**< frames the CAN queue refused (full) */
    uint8_t       aui8_ivt_counter[3]; /**< IVT-S 4-bit message counters: I, T, As */
} AMS_Sim_State_t;

/** @brief Session start; prints one console line saying the data are simulated. */
void vd_Sim_Task_Init(void);

/** @brief One cycle at tick ui32_now_ms: advance the session, publish what is due. */
void vd_Sim_Task_Step(uint32_t ui32_now_ms);

/** @brief Thread body: vd_Sim_Task_Step() every SIM_TASK_PERIOD_MS, forever. */
void vd_Sim_Manager_TaskProcess(void);

/** @brief Copy of the state (tests, diagnostics). */
AMS_Sim_State_t Sim_GetState(void);

#endif /* MIDDLEWARE_AMS_SIM_TASK_H_ */
