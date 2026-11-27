/**
 * @file    PowertrainPage.hpp
 * @brief   Powertrain page (CAN2 data): Sevcon inverter Id / Iq (target and
 *          measured), Ud / Uq, motor RMS current and temperature, DC bus
 *          voltage and battery current as the inverter sees them, torque
 *          demand / actual; IVT-S current, charge counter, shunt temperature
 *          and lost frames.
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
    static const int INVERTER_ROWS = 3;
    static const int VALUE_COUNT = (INVERTER_ROWS + 1) * COLUMNS;

    touchgfx::TextArea labels[VALUE_COUNT];
    ValueText values[VALUE_COUNT];

    void updateInverter(const DashboardData_t& data);
    void updateIvt(const DashboardData_t& data);
};

#endif // POWERTRAINPAGE_HPP
