/**
 * @file    SystemPage.hpp
 * @brief   System page: 12 V battery (PB1), MCU temperature, SD logger state
 *          (recording / waiting for a card / off, write errors, dropped
 *          records) with the Aux button hint, and GPS: fix, speed, UTC time
 *          and date, latitude / longitude, fix losses.
 */
#ifndef SYSTEMPAGE_HPP
#define SYSTEMPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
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
    static const int LABEL_COUNT = 13;

    touchgfx::TextArea labels[LABEL_COUNT];
    int labelCount;

    ValueText battery12vText;
    ValueText mcuTempText;
    ValueText sdStateText;
    ValueText sdErrorsText;

    touchgfx::Box gpsFixBox;
    touchgfx::TextArea gpsFixText;
    touchgfx::TextArea gpsNoFixText;
    int gpsFixState;  // -1 stale, 0 no fix, 1 fix
    ValueText gpsSpeedText;
    ValueText gpsTimeText;
    ValueText gpsDateText;
    ValueText latitudeText;
    ValueText longitudeText;
    ValueText fixLossesText;

    touchgfx::TextArea& addLabel(touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width);
    void setupGps();
    void updateAdc(const DashboardData_t& data);
    void updateVehicle(const DashboardData_t& data);
    void updateLogger(const DashboardSystem_t& system);
    void updateGps(const DashboardData_t& data);
    void updateGpsClock(const DashboardGps_t& gps);
    void updateGpsPosition(const DashboardGps_t& gps);
    void setGpsFixState(int state);
};

#endif // SYSTEMPAGE_HPP
