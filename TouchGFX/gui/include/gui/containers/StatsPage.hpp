/**
 * @file    StatsPage.hpp
 * @brief   MAX page: extremes since the dashboard was switched on
 *          (DashboardData_t.peaks, PeakTracker), for a quick look back in the
 *          box. 17 values in 5 rows, one group per colour (stripe on the left
 *          and label colour): battery (pack V max / min, cell max / min, cell
 *          delta max, 12 V min), temperatures (pack, motor, inverter), motor
 *          (GPS speed, rpm, torque, power) and currents (battery, regen,
 *          |Id|, |Iq|). "---" = not seen yet.
 */
#ifndef STATSPAGE_HPP
#define STATSPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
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
    static const int VALUE_COUNT = 17;
    static const int GROUP_COUNT = 4;

    touchgfx::Box stripes[GROUP_COUNT];
    touchgfx::TextArea labels[VALUE_COUNT];
    ValueText values[VALUE_COUNT];

    void updateBattery(const DashboardPeaks_t& peaks);
    void updateTemperatures(const DashboardPeaks_t& peaks);
    void updateMotor(const DashboardPeaks_t& peaks);
    void updateCurrents(const DashboardPeaks_t& peaks);
};

#endif // STATSPAGE_HPP
