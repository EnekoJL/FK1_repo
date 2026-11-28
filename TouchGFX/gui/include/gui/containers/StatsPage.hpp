/**
 * @file    StatsPage.hpp
 * @brief   MAX page: extremes since the dashboard was switched on
 *          (DashboardData_t.peaks, PeakTracker), for a quick look back in the
 *          box. Pack / cell voltage max and min, pack / motor / inverter
 *          temperature, cell delta, GPS speed, rpm, torque, power, battery /
 *          regen / motor RMS currents, regen power, |Id| / |Iq|, 12 V min and
 *          how many times BMS_OK opened. "---" = not seen yet.
 */
#ifndef STATSPAGE_HPP
#define STATSPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class StatsPage : public touchgfx::Container
{
public:
    StatsPage();

    void setup();
    void update(const DashboardData_t& data);

private:
    static const int COLUMNS = 4;
    static const int VALUE_COUNT = 20;   // 5 rows of 4

    touchgfx::TextArea labels[VALUE_COUNT];
    ValueText values[VALUE_COUNT];

    void updateBattery(const DashboardPeaks_t& peaks);
    void updateRide(const DashboardPeaks_t& peaks);
    void updateCurrents(const DashboardPeaks_t& peaks);
};

#endif // STATSPAGE_HPP
