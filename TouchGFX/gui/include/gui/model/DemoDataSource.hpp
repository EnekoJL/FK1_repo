/**
 * @file    DemoDataSource.hpp
 * @brief   Deterministic demo data for the dashboard (no firmware needed).
 *          Only built when DASHBOARD_DEMO_DATA is 1 (see Model.hpp).
 *
 *          One step per GUI tick (60 Hz). Simulated lap of ~21 s, repeated:
 *            - accelerations and braking (rpm 1500..6800, through the red zone),
 *              throttle with regen, torque, Id / Iq, Ud / Uq, motor current,
 *              battery current / sag (Sevcon), heatsink up to the derating red,
 *            - slow drift of pack voltage, temperatures, 12 V,
 *            - cell #7 sags under load (amber / red), pack NTC #3 runs hot,
 *              pack NTC #5 reads open for a while ("---"),
 *            - every 20 s one data domain goes stale for 3 s ("---"),
 *            - a GPS fix outage and a BMS cell-voltage fault now and then,
 *            - SD recording cycle (off / waiting for card / REC; each recording
 *              adds a file on the FILES page) and a short
 *              BMS_OK (PG10) trip every 90 s.
 */
#ifndef DEMODATASOURCE_HPP
#define DEMODATASOURCE_HPP

#include <gui/model/DashboardData.hpp>

class DemoDataSource
{
public:
    DemoDataSource();

    /** Advances the demo by one GUI tick (1/60 s). */
    void step();

    const DashboardData_t& getData() const
    {
        return data;
    }

private:
    DashboardData_t data;
    uint32_t tick;
    int32_t throttle_percent_x10;  // smoothed throttle

    void stepPowertrain();
    void stepBattery();
    void stepSensors();
    void stepGps();
    void stepSystem();
    void stepFiles();
    void stepFreshness();
    void computeCellStats();
    void computeThermalStats();
};

#endif // DEMODATASOURCE_HPP
