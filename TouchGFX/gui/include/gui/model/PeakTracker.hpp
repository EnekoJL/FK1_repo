/**
 * @file    PeakTracker.hpp
 * @brief   Extremes since power-on for the MAX page (quick look in the box):
 *          pack / cell voltage max and min, temperatures, speed, rpm, torque,
 *          power, battery / regen / motor currents, Id / Iq, 12 V min and how
 *          many times BMS_OK opened.
 *
 *          Fed with every snapshot the Model gets (20 Hz on the board, 60 Hz
 *          in the simulator). Only fresh domains count; an open NTC and the
 *          GPS speed without fix are ignored. Never reset: power-cycle the
 *          dashboard to start again. Plain C++, no TouchGFX.
 */
#ifndef PEAKTRACKER_HPP
#define PEAKTRACKER_HPP

#include <gui/model/DashboardData.hpp>

class PeakTracker
{
public:
    PeakTracker();

    /** Folds the snapshot into the extremes and writes them to data.peaks. */
    void update(DashboardData_t& data);

    const DashboardPeaks_t& getPeaks() const
    {
        return peaks;
    }

private:
    DashboardPeaks_t peaks;
    bool safetyWasOk;

    void updateBms(const DashboardData_t& data);
    void updatePowertrain(const DashboardData_t& data);
    void updateOthers(const DashboardData_t& data);
};

#endif // PEAKTRACKER_HPP
