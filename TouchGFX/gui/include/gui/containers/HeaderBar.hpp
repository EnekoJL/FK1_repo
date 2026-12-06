/**
 * @file    HeaderBar.hpp
 * @brief   Fixed header shown on every page:
 *            - total pack voltage, big (MotoStudent D.7.2: always visible;
 *              "---" in red when the BMS data is not fresh, D.7.2.4),
 *            - status chips: GPS fix, BMS (red = BMS_OK PG10 open), inverter
 *              fresh, BMS fault, REC (SD recording, a button held 1 s),
 *              and SIM (amber, left of them) only when the data are invented,
 *            - page dots,
 *            - GPS time in Spanish local time (UTC + DASH_LOCAL_UTC_OFFSET_h),
 *            - rider alert banner (DashboardAlerts) over the chips and dots,
 *              red, blinking, while an alert is active (+ DASH_ALERT_MIN_SHOW_TICKS).
 *          A tap on the header switches the light / dark theme (setTapAction).
 */
#ifndef HEADERBAR_HPP
#define HEADERBAR_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/PainterRGB565.hpp>
#include <touchgfx/Callback.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class HeaderBar : public touchgfx::Container
{
public:
    static const uint8_t PAGE_COUNT = 5;

    HeaderBar();

    void setup();
    void update(const DashboardData_t& data);
    void setSelectedPage(uint8_t page);

    /** Every frame: blinks the REC chip while a recording waits for the SD
     *  card, blinks the alert banner and counts its minimum show time. */
    void tick();

    /** Called on a tap on the header (theme switch). */
    void setTapAction(touchgfx::GenericCallback<>& callback)
    {
        tapAction = &callback;
    }

    virtual void handleClickEvent(const touchgfx::ClickEvent& event);

private:
    enum ChipId
    {
        CHIP_GPS,
        CHIP_BMS,
        CHIP_INVERTER,
        CHIP_FAULT,
        CHIP_REC,
        CHIP_COUNT
    };

    enum ChipState
    {
        CHIP_OFF,       // stale / no data
        CHIP_GOOD,
        CHIP_WARNING,
        CHIP_ALARM
    };

    touchgfx::Box background;
    touchgfx::Box divider;
    ValueText packVoltage;
    touchgfx::Box chipBoxes[CHIP_COUNT];
    touchgfx::TextArea chipTexts[CHIP_COUNT];
    touchgfx::Box simChipBox;       // shown only with invented data (b_sim_data)
    touchgfx::TextArea simChipText;
    ChipState chipStates[CHIP_COUNT];
    touchgfx::Circle pageDots[PAGE_COUNT];
    touchgfx::PainterRGB565 dotSelectedPainter;
    touchgfx::PainterRGB565 dotPainter;
    uint8_t selectedPage;
    ValueText gpsTime;
    bool recWaiting;      // armed but not recording (no / bad SD card): REC chip blinks
    uint8_t blinkTicks;

    // Rider alert banner: drawn over the chips and page dots (DashboardAlerts).
    touchgfx::Box alertBox;
    ValueText alertText;
    bool alertShown;
    bool alertBlinkDark;
    uint8_t alertBlinkTicks;
    uint16_t alertHoldTicks;   // > 0: keep the banner although the cause is gone
    touchgfx::GenericCallback<>* tapAction;

    void setupAlert();
    void updateAlert(const DashboardData_t& data);
    void tickAlert();
    void setAlertVisible(bool visible);

    void setupChips();
    void setupSimChip();
    void setupPageDots();
    void setChip(ChipId chip, ChipState state);
    void updatePackVoltage(const DashboardData_t& data);
    void updateChips(const DashboardData_t& data);
    void updateGpsTime(const DashboardData_t& data);
};

#endif // HEADERBAR_HPP
