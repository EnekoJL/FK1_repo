/**
 * @file    PowertrainPage.hpp
 * @brief   Powertrain page (CAN2 data): Sevcon inverter Id / Iq (target and
 *          measured), Ud / Uq, motor RMS current and temperature, DC bus
 *          voltage and battery current as the inverter sees them, torque
 *          demand / actual, inverter heatsink temperature, battery power and
 *          throttle. No IVT-S on this bike.
 */
#ifndef POWERTRAINPAGE_HPP
#define POWERTRAINPAGE_HPP

#include <touchgfx/containers/Container.hpp>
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
    static const int COLUMNS = 4;
    static const int VALUE_COUNT = 15;   // 4 rows of 4, the last one with 3

    touchgfx::TextArea labels[VALUE_COUNT];
    ValueText values[VALUE_COUNT];

    void showStale();
};

#endif // POWERTRAINPAGE_HPP
