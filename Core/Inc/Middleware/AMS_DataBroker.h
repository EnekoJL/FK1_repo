/**
 * @file    DataBroker.h
 * @brief   Centralized vehicle state manager (Shared-State / Blackboard
 *          pattern — see docs/architecture/Data_Broker.md; this is NOT Pub/Sub, there
 *          is no topic subscription or notify-on-change).
 * @author  Eneko Juanena
 * @date    March 6, 2026
 */

#ifndef AMS_DATABROKER_H_
#define AMS_DATABROKER_H_

#include "AMS_DataTypes.h"
#include <stdbool.h>

/* --- Initialization --- */
/**
 * @brief  Initializes mutexes and synchronization objects of DataBroker.
 */
void vd_Broker_Init(void);

/**
 * @brief  Number of times a Broker Get/Set has failed to acquire its mutex
 *         within BROKER_MUTEX_TIMEOUT_MS. Should stay 0 in normal operation.
 *         A non-zero/increasing value means some task is holding a broker
 *         mutex too long (bug) — surfaced by AMS_Logger_Task via the RED LED.
 * @retval Total fault count since boot.
 */
uint32_t ui32_Broker_GetFaultCount(void);

/* --- Getters (Thread-Safe Reads) --- */
/**
 * @brief  Safely retrieves vehicle physical state snapshot.
 * @param  p_copy: Pointer to destination structure.
 * @retval bool: true if copy succeeded, false on mutex timeout/error.
 */
bool b_Broker_Get_VehicleState(Vehicle_Data_t *p_copy);

/**
 * @brief  Safely retrieves raw ADC data snapshot.
 * @param  p_copy: Pointer to destination structure.
 * @retval bool: true if copy succeeded, false on mutex timeout/error.
 */
bool b_Broker_Get_ADCData(AMS_ADC_Data_t *p_copy);

/* --- Setters (Thread-Safe Writes) --- */
/**
 * @brief  Safely updates vehicle physical state.
 * @param  p_new_data: Pointer to source structure.
 * @retval bool: true if update succeeded, false on mutex timeout/error.
 */
bool b_Broker_Update_VehicleState(const Vehicle_Data_t *p_new_data);

/**
 * @brief  Safely updates raw ADC data.
 * @param  p_new_data: Pointer to source structure.
 * @retval bool: true if update succeeded, false on mutex timeout/error.
 */
bool b_Broker_Update_ADCData(const AMS_ADC_Data_t *p_new_data);

/* ----- GPS Data ----- */
/**
 * @brief Writes a new GPS snapshot into the DataBroker.
 *        Called by AMS_GPS_Task after each parsed RMC/GGA sentence.
 * @param p_new_data  Pointer to the new GPS_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_GPSData(const GPS_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest GPS data.
 * @param p_copy  Pointer to the GPS_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_GPSData(GPS_Data_t *p_copy);

/* ----- Telemetry Data ----- */
/**
 * @brief Writes new calculated telemetry into the DataBroker.
 * @param p_new_data  Pointer to the new AMS_Telemetry_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_TelemetryData(const AMS_Telemetry_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest telemetry data.
 * @param p_copy  Pointer to the AMS_Telemetry_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_TelemetryData(AMS_Telemetry_Data_t *p_copy);

/* ----- Powertrain Data (Sevcon Gen4 CAN TPDO1..4) ----- */
/**
 * @brief Writes a new powertrain snapshot into the DataBroker.
 *        Called by AMS_CAN_Task after each parsed inverter status frame.
 * @param p_new_data  Pointer to the new AMS_Powertrain_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_PowertrainData(const AMS_Powertrain_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest powertrain data.
 * @param p_copy  Pointer to the AMS_Powertrain_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_PowertrainData(AMS_Powertrain_Data_t *p_copy);

/* ----- Battery Stats Data (placeholder — see AMS_BatteryStats_Data_t) ----- */
/**
 * @brief Writes a new battery-stats snapshot into the DataBroker.
 *        Will be called by a future BMS task after each charge/thermal/
 *        current fold — no producer exists yet, see AMS_BatteryStats_Data_t.
 * @param p_new_data  Pointer to the new AMS_BatteryStats_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_BatteryStats(const AMS_BatteryStats_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest battery-stats data.
 * @param p_copy  Pointer to the AMS_BatteryStats_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_BatteryStats(AMS_BatteryStats_Data_t *p_copy);

/* ----- BMS Data (placeholder — see AMS_BMS_Data_t) ----- */
/**
 * @brief Writes a new BMS snapshot into the DataBroker.
 * @param p_new_data  Pointer to the new AMS_BMS_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_BMSData(const AMS_BMS_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest BMS data.
 * @param p_copy  Pointer to the AMS_BMS_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_BMSData(AMS_BMS_Data_t *p_copy);

/* ----- Coolant pump (single writer: AMS_Pump_Control) ----- */
/**
 * @brief Writes the pump command (duty, mode, output status) into the DataBroker.
 * @param p_new_data  Pointer to the new AMS_Pump_Data_t to store.
 * @retval true if successful.
 */
bool b_Broker_Update_PumpData(const AMS_Pump_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest pump command.
 * @param p_copy  Pointer to the AMS_Pump_Data_t that will receive the copy.
 * @retval true if successful.
 */
bool b_Broker_Get_PumpData(AMS_Pump_Data_t *p_copy);

/* ----- Pack current, IVT-S (single writer: AMS_CAN_Task) ----- */
/**
 * @brief Writes the latest IVT-S pack current into the DataBroker.
 * @param p_new_data  Pointer to the new AMS_PackCurrent_Data_t to store.
 * @retval true on success, false on NULL, not initialised or mutex timeout.
 */
bool b_Broker_Update_PackCurrentData(const AMS_PackCurrent_Data_t *p_new_data);

/**
 * @brief Returns a safe copy of the latest IVT-S pack current.
 * @param p_copy  Pointer to the AMS_PackCurrent_Data_t that will receive the copy.
 * @retval true on success, false on NULL, not initialised or mutex timeout.
 */
bool b_Broker_Get_PackCurrentData(AMS_PackCurrent_Data_t *p_copy);

/* ----- Safety Flags (freshness) ----- */
/**
 * @brief Computes and returns the current freshness of every data domain.
 *        A domain is "fresh" if its last Update_* call happened within its
 *        allowed max-age window (see BROKER_MAX_AGE_*_MS in the .c file).
 *        Flag only — the Broker takes no corrective action on staleness,
 *        it just reports it. Callers decide what to do.
 * @param p_copy  Pointer to the AMS_Safety_Flags_t that will receive the result.
 * @retval true if successful.
 */
bool b_Broker_Get_SafetyFlags(AMS_Safety_Flags_t *p_copy);

/* ----- Full Snapshot ----- */
/**
 * @brief Convenience: fetches every domain (vehicle, bms, sensors, gps,
 *        telemetry, powertrain, battery stats, pump, safety flags) in one
 *        call. Internally calls each individual Getter in turn — no new lock is introduced, so this
 *        is not an atomic "all-or-nothing" snapshot across domains.
 * @param p_copy  Pointer to the AMS_Data_t that will receive the copy.
 * @retval true if every individual Getter succeeded.
 */
bool b_Broker_Get_AllData(AMS_Data_t *p_copy);

/**
 * @brief  Testing_FK1, for the TouchGFX task: like b_Broker_Get_AllData() but
 *         never waits (try-lock per domain). A domain whose mutex is busy is
 *         left as it was in @p p_copy (keep one persistent copy and call this
 *         every GUI update); the freshness flags (p_copy->safety) are always
 *         recomputed, so stale data is still detected.
 * @retval true  every domain was copied this call.
 * @retval false at least one domain was busy (kept old), or not initialised.
 */
bool b_Broker_TryGet_AllData(AMS_Data_t *p_copy);

#endif /* AMS_DATABROKER_H_ */
