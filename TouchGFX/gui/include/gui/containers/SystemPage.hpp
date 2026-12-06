/**
 * @file    SystemPage.hpp
 * @brief   System page: 12 V battery (PB1), MCU temperature, SD logger state
 *          (recording / waiting for a card / off, write errors, dropped
 *          records) with the button hint. GPS: only the header chip / clock
 *          and the RIDE speed (GPS block removed 2026-12-06, user).
 */
#ifndef SYSTEMPAGE_HPP
#define SYSTEMPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class SystemPage : public touchgfx::Container
{
public:
    SystemPage();

    void setup();
    void update(const DashboardData_t& data);

private:
    static const int LABEL_COUNT = 5;

    touchgfx::TextArea labels[LABEL_COUNT];
    int labelCount;

    ValueText battery12vText;
    ValueText mcuTempText;
    ValueText sdStateText;
    ValueText sdErrorsText;

    touchgfx::TextArea& addLabel(touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width);
    void updateAdc(const DashboardData_t& data);
    void updateVehicle(const DashboardData_t& data);
    void updateLogger(const DashboardSystem_t& system);
};

#endif // SYSTEMPAGE_HPP
