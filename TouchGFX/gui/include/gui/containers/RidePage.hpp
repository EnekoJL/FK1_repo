/**
 * @file    RidePage.hpp
 * @brief   Main page: rev counter, rpm digits, GPS speed, throttle (with
 *          regen zone), actual vs demanded torque, right column battery
 *          temperature (hottest pack NTC), motor and inverter heatsink
 *          temperature, 12 V battery, and the red-zone shift light.
 */
#ifndef RIDEPAGE_HPP
#define RIDEPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/Bar.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/containers/RpmGauge.hpp>
#include <gui/model/DashboardData.hpp>

class RidePage : public touchgfx::Container
{
public:
    RidePage();

    void setup();
    void update(const DashboardData_t& data);

    /** Called every GUI tick while the page is shown (gauge smoothing, shift light). */
    void tick();

private:
    static const int16_t RPM_TEXT_PERIOD_TICKS = 4;  // rpm digits at 15 Hz, the arc at 60 Hz
    static const int16_t FRAME_THICKNESS = 6;

    RpmGauge gauge;
    ValueText rpmText;
    touchgfx::TextArea rpmUnit;
    ValueText speedText;
    touchgfx::TextArea speedUnit;

    touchgfx::TextArea throttleLabel;
    Bar throttleBar;
    ValueText throttleText;
    touchgfx::TextArea regenLabel;

    touchgfx::TextArea batteryTempLabel;
    ValueText batteryTempText;
    touchgfx::TextArea battery12vLabel;
    ValueText battery12vText;
    touchgfx::TextArea motorTempLabel;
    ValueText motorTempText;
    touchgfx::TextArea heatsinkTempLabel;
    ValueText heatsinkTempText;

    touchgfx::TextArea torqueLabel;
    Bar torqueBar;
    touchgfx::Box torqueDemandMarker;
    ValueText torqueText;

    touchgfx::Box shiftFrame[4];
    bool shiftFrameOn;

    bool powertrainFresh;
    uint16_t tickCount;

    void setupLabel(touchgfx::TextArea& label, touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width, uint32_t rgb);
    void setupShiftFrame();
    void updatePowertrain(const DashboardData_t& data);
    void showPowertrainStale();
    void updateSpeed(const DashboardData_t& data);
    void updateTemperatures(const DashboardPowertrain_t& powertrain);
    void updateTorque(const DashboardPowertrain_t& powertrain);
    void updateBatteryTemp(const DashboardData_t& data);
    void update12v(const DashboardData_t& data);
    void updateRpmText();
    void updateShiftLight();
    void setShiftFrame(bool on);
};

#endif // RIDEPAGE_HPP
