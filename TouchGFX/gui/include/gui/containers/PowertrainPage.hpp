/**
 * @file    PowertrainPage.hpp
 * @brief   Powertrain page (CAN2 data): Sevcon inverter Id / Iq (target and
 *          measured), Ud / Uq, motor RMS current and temperature, DC bus
 *          voltage and battery current as the inverter sees them, torque
 *          demand / actual, inverter heatsink temperature, battery power and
 *          throttle. No IVT-S on this bike. One row per colour group, as
 *          MAX: motor (pink), battery (blue), temperatures (violet), dq
 *          control (teal, 2 rows).
 */
#ifndef POWERTRAINPAGE_HPP
#define POWERTRAINPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class PowertrainPage : public touchgfx::Container
{
public:
    PowertrainPage();

    void setup();
    void update(const DashboardData_t& data);

private:
    static const int VALUE_COUNT = 15;
    static const int GROUP_COUNT = 4;

    touchgfx::Box stripes[GROUP_COUNT];
    touchgfx::TextArea labels[VALUE_COUNT];
    ValueText values[VALUE_COUNT];

    void showStale();
};

#endif // POWERTRAINPAGE_HPP
