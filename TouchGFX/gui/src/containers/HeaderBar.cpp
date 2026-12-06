#include <gui/containers/HeaderBar.hpp>
#include <gui/common/DashboardAlerts.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
const int16_t VOLTAGE_WIDTH = 220;
const int16_t CHIP_X = 246;
const int16_t CHIP_Y = 18;
const int16_t CHIP_WIDTH = 54;
const int16_t CHIP_HEIGHT = 28;
const int16_t CHIP_STEP = 58;
const int16_t SIM_CHIP_X = CHIP_X - CHIP_STEP;  // left of GPS, right of the pack voltage text
const int16_t DOT_X = 562;   // 5 dots end before the time (TIME_X)
const int16_t DOT_STEP = 14;
const int16_t DOT_RADIUS = 5;
const int16_t TIME_X = 660;
const uint8_t REC_BLINK_HALF_PERIOD_TICKS = 30;  // 1 Hz
const int32_t NO_TIME_KEY = -1;  // key of the "--:--:--" text (a real time is >= 0)
const int16_t ALERT_X = SIM_CHIP_X;            // from the SIM chip ...
const int16_t ALERT_WIDTH = TIME_X - 8 - ALERT_X;  // ... to the clock
const int16_t ALERT_Y = 8;
const int16_t ALERT_HEIGHT = HEADER_HEIGHT - 2 - 2 * ALERT_Y;
const uint8_t ALERT_BLINK_HALF_PERIOD_TICKS = 15;  // 2 Hz
} // namespace

HeaderBar::HeaderBar()
    : selectedPage(0), recWaiting(false), blinkTicks(0),
      alertShown(false), alertBlinkDark(false), alertBlinkTicks(0), alertHoldTicks(0), tapAction(0)
{
}

void HeaderBar::setup()
{
    setPosition(0, 0, SCREEN_WIDTH, HEADER_HEIGHT);
    setTouchable(true);   // a tap switches the theme

    background.setPosition(0, 0, SCREEN_WIDTH, HEADER_HEIGHT);
    background.setColor(color(RGB_PANEL));
    add(background);
    divider.setPosition(0, HEADER_HEIGHT - 2, SCREEN_WIDTH, 2);
    divider.setColor(color(RGB_DIVIDER));
    add(divider);

    packVoltage.setup(TypedText(T_WC_HEADER_VOLTAGE), MARGIN, 2, VOLTAGE_WIDTH, 60, RGB_DANGER);
    packVoltage.showDashes();
    add(packVoltage);

    setupChips();
    setupSimChip();
    setupPageDots();

    gpsTime.setup(TypedText(T_WC_TIME_R), TIME_X, 10, SCREEN_WIDTH - MARGIN - TIME_X, 44, RGB_STALE);
    gpsTime.showText(NO_TIME_KEY, "--:--:--");
    add(gpsTime);

    setupAlert();   // last: drawn over the chips and dots
}

void HeaderBar::setupAlert()
{
    alertBox.setPosition(ALERT_X, ALERT_Y, ALERT_WIDTH, ALERT_HEIGHT);
    alertBox.setColor(color(RGB_DANGER));
    alertBox.setVisible(false);
    add(alertBox);
    alertText.setup(TypedText(T_WC_VALUE_C), ALERT_X, ALERT_Y + 3, ALERT_WIDTH, ALERT_HEIGHT - 3, RGB_ON_FILL);
    alertText.setVisible(false);
    add(alertText);
}

void HeaderBar::handleClickEvent(const ClickEvent& event)
{
    if (event.getType() == ClickEvent::RELEASED && tapAction != 0 && tapAction->isValid())
    {
        tapAction->execute();
    }
}

void HeaderBar::setupChips()
{
    static const TypedTextId CHIP_TEXT_IDS[CHIP_COUNT] = { T_CHIP_GPS, T_CHIP_BMS, T_CHIP_INV, T_CHIP_FAULT, T_CHIP_REC };
    for (int i = 0; i < CHIP_COUNT; i++)
    {
        const int16_t x = CHIP_X + i * CHIP_STEP;
        chipBoxes[i].setPosition(x, CHIP_Y, CHIP_WIDTH, CHIP_HEIGHT);
        add(chipBoxes[i]);
        chipTexts[i].setTypedText(TypedText(CHIP_TEXT_IDS[i]));
        chipTexts[i].setPosition(x, CHIP_Y + 3, CHIP_WIDTH, CHIP_HEIGHT - 3);
        add(chipTexts[i]);
        chipStates[i] = CHIP_GOOD;  // anything but OFF, so the first setChip() paints it
        setChip(static_cast<ChipId>(i), CHIP_OFF);
    }
}

void HeaderBar::setupSimChip()
{
    simChipBox.setPosition(SIM_CHIP_X, CHIP_Y, CHIP_WIDTH, CHIP_HEIGHT);
    simChipBox.setColor(color(RGB_WARNING));
    simChipBox.setVisible(false);
    add(simChipBox);
    simChipText.setTypedText(TypedText(T_CHIP_SIM));
    simChipText.setPosition(SIM_CHIP_X, CHIP_Y + 3, CHIP_WIDTH, CHIP_HEIGHT - 3);
    simChipText.setColor(color(RGB_BACKGROUND));
    simChipText.setVisible(false);
    add(simChipText);
}

void HeaderBar::setupPageDots()
{
    dotSelectedPainter.setColor(color(RGB_TEXT));
    dotPainter.setColor(color(RGB_STALE));
    for (int i = 0; i < PAGE_COUNT; i++)
    {
        pageDots[i].setPosition(DOT_X + i * DOT_STEP - DOT_RADIUS, HEADER_HEIGHT / 2 - DOT_RADIUS,
                                2 * DOT_RADIUS, 2 * DOT_RADIUS);
        pageDots[i].setCircle(DOT_RADIUS, DOT_RADIUS, DOT_RADIUS);
        pageDots[i].setLineWidth(0);  // filled
        pageDots[i].setPainter(i == selectedPage ? dotSelectedPainter : dotPainter);
        add(pageDots[i]);
    }
}

void HeaderBar::setSelectedPage(uint8_t page)
{
    if (page == selectedPage || page >= PAGE_COUNT)
    {
        return;
    }
    pageDots[selectedPage].setPainter(dotPainter);
    pageDots[selectedPage].invalidate();
    selectedPage = page;
    pageDots[selectedPage].setPainter(dotSelectedPainter);
    pageDots[selectedPage].invalidate();
}

void HeaderBar::update(const DashboardData_t& data)
{
    updatePackVoltage(data);
    updateChips(data);
    updateGpsTime(data);
    updateAlert(data);
}

void HeaderBar::updateAlert(const DashboardData_t& data)
{
    const DashboardAlerts::Alert_t alert = DashboardAlerts::evaluate(data);
    if (alert.id == DashboardAlerts::ALERT_NONE)
    {
        if (alertHoldTicks == 0)
        {
            setAlertVisible(false);
        }
        return;   // within the hold time the last text stays
    }
    alertHoldTicks = DASH_ALERT_MIN_SHOW_TICKS;
    const int32_t key = DashboardFormat::textKey(alert.text);
    if (!alertText.isShowing(key))
    {
        alertText.showText(key, alert.text);
    }
    setAlertVisible(true);
}

void HeaderBar::setAlertVisible(bool visible)
{
    if (visible == alertShown)
    {
        return;
    }
    alertShown = visible;
    alertBlinkDark = false;
    alertBlinkTicks = 0;
    alertBox.setColor(color(RGB_DANGER));
    alertBox.setVisible(visible);
    alertText.setVisible(visible);
    alertBox.invalidate();   // also uncovers the chips and dots when hidden
}

void HeaderBar::tickAlert()
{
    if (!alertShown)
    {
        return;
    }
    if (alertHoldTicks > 0)
    {
        alertHoldTicks--;
    }
    if (++alertBlinkTicks >= ALERT_BLINK_HALF_PERIOD_TICKS)
    {
        alertBlinkTicks = 0;
        alertBlinkDark = !alertBlinkDark;
        alertBox.setColor(color(alertBlinkDark ? RGB_ALERT_BLINK : RGB_DANGER));
        alertBox.invalidate();
    }
}

void HeaderBar::updatePackVoltage(const DashboardData_t& data)
{
    if (!data.fresh.b_bms_data_fresh)
    {
        packVoltage.showDashes();
        packVoltage.setRgb(RGB_DANGER);
        return;
    }
    const int32_t pack_mV = (int32_t)data.bms.ui32_pack_voltage_mV;
    packVoltage.showNumber(pack_mV, 1000, 1, " V");
    packVoltage.setRgb(DashboardFormat::rgbForPackVoltage(pack_mV));
}

void HeaderBar::updateChips(const DashboardData_t& data)
{
    ChipState gps = CHIP_OFF;
    if (data.fresh.b_gps_data_fresh)
    {
        gps = data.gps.b_fix_valid ? CHIP_GOOD : CHIP_WARNING;
    }
    setChip(CHIP_GPS, gps);
    // BMS: red whenever BMS_OK (PG10) is LOW, even with no fresh BMS data
    // (a dead isoSPI link is exactly when the safety loop opens).
    ChipState bms = data.fresh.b_bms_data_fresh ? CHIP_GOOD : CHIP_OFF;
    if (!data.system.b_bms_safety_ok)
    {
        bms = CHIP_ALARM;
    }
    setChip(CHIP_BMS, bms);
    setChip(CHIP_INVERTER, data.fresh.b_powertrain_data_fresh ? CHIP_GOOD : CHIP_OFF);

    if (simChipBox.isVisible() != data.system.b_sim_data)
    {
        simChipBox.setVisible(data.system.b_sim_data);
        simChipText.setVisible(data.system.b_sim_data);
        simChipBox.invalidate();
    }

    const bool fault = data.fresh.b_bms_data_fresh && (data.bms.ui32_fault_flags != 0u);
    setChip(CHIP_FAULT, fault ? CHIP_ALARM : CHIP_OFF);

    // REC: red = recording; armed without recording = amber blinking (tick()).
    recWaiting = data.system.b_record_armed && !data.system.b_recording;
    if (data.system.b_recording)
    {
        setChip(CHIP_REC, CHIP_ALARM);
    }
    else if (!recWaiting)
    {
        setChip(CHIP_REC, CHIP_OFF);
    }
}

void HeaderBar::tick()
{
    tickAlert();
    if (!recWaiting)
    {
        blinkTicks = 0;
        return;
    }
    if (blinkTicks == 0)
    {
        setChip(CHIP_REC, (chipStates[CHIP_REC] == CHIP_WARNING) ? CHIP_OFF : CHIP_WARNING);
    }
    blinkTicks = (uint8_t)((blinkTicks + 1) % REC_BLINK_HALF_PERIOD_TICKS);
}

void HeaderBar::setChip(ChipId chip, ChipState state)
{
    if (chipStates[chip] == state)
    {
        return;
    }
    chipStates[chip] = state;

    uint32_t boxRgb = RGB_TRACK;
    uint32_t textRgb = RGB_STALE;
    switch (state)
    {
    case CHIP_GOOD:
        boxRgb = RGB_OK;
        textRgb = RGB_BACKGROUND;
        break;
    case CHIP_WARNING:
        boxRgb = RGB_WARNING;
        textRgb = RGB_BACKGROUND;
        break;
    case CHIP_ALARM:
        boxRgb = RGB_DANGER;
        textRgb = RGB_ON_FILL;
        break;
    case CHIP_OFF:
    default:
        break;
    }
    chipBoxes[chip].setColor(color(boxRgb));
    chipTexts[chip].setColor(color(textRgb));
    chipBoxes[chip].invalidate();
}

void HeaderBar::updateGpsTime(const DashboardData_t& data)
{
    if (!data.fresh.b_gps_data_fresh)
    {
        if (!gpsTime.isShowing(NO_TIME_KEY))
        {
            gpsTime.showText(NO_TIME_KEY, "--:--:--");
        }
        gpsTime.setRgb(RGB_STALE);
        return;
    }
    const unsigned hour = (data.gps.ui8_hour + DASH_LOCAL_UTC_OFFSET_h) % 24u;   // local time, wraps at midnight
    const int32_t key = (int32_t)(hour * 3600u + data.gps.ui8_minute * 60u + data.gps.ui8_second);
    if (!gpsTime.isShowing(key))
    {
        char text[12];
        snprintf(text, sizeof(text), "%02u:%02u:%02u", hour, data.gps.ui8_minute, data.gps.ui8_second);
        gpsTime.showText(key, text);
    }
    gpsTime.setRgb(RGB_TEXT);
}
