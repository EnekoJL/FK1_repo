#include <gui/containers/SystemPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
const int16_t COLUMN_WIDTH = 192;
const int16_t ROW1_LABEL_Y = 10;
const int16_t ROW1_VALUE_Y = 32;
const int16_t HINT_Y = 88;
const int16_t GPS_LABEL_Y = 140;
const int16_t GPS_VALUE_Y = 164;
const int16_t POS_LABEL_Y = 236;
const int16_t POS_VALUE_Y = 260;
const int16_t POS_WIDTH = 288;
const int16_t GPS_FIX_WIDTH = 96;
const int16_t GPS_FIX_HEIGHT = 30;
const int16_t VALUE_HEIGHT = 42;

enum GpsFixState
{
    GPS_STALE = -1,
    GPS_NO_FIX = 0,
    GPS_FIX = 1
};

/* Keys of the SD state texts (ValueText redraws only when the key changes). */
enum SdStateKey
{
    SD_KEY_OFF = 0,
    SD_KEY_WAITING = 1,
    SD_KEY_RECORDING = 2
};
const int32_t NO_DATA_KEY = -1;

void showDashes(ValueText& text)
{
    text.showDashes();
    text.setRgb(RGB_STALE);
}

int16_t columnX(int column)
{
    return (int16_t)(MARGIN + column * COLUMN_WIDTH);
}
} // namespace

SystemPage::SystemPage()
    : labelCount(0), gpsFixState(GPS_NO_FIX)
{
}

TextArea& SystemPage::addLabel(TypedTextId textId, int16_t x, int16_t y, int16_t width)
{
    TextArea& label = labels[labelCount++];
    label.setTypedText(TypedText(textId));
    label.setPosition(x, y, width, 26);
    label.setColor(color(RGB_LABEL));
    add(label);
    return label;
}

void SystemPage::setup()
{
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);

    addLabel(T_LBL_12V, columnX(0), ROW1_LABEL_Y, COLUMN_WIDTH);
    addLabel(T_LBL_MCU, columnX(1), ROW1_LABEL_Y, COLUMN_WIDTH);
    addLabel(T_LBL_SD, columnX(2), ROW1_LABEL_Y, COLUMN_WIDTH);
    addLabel(T_LBL_SD_ERRORS, columnX(3), ROW1_LABEL_Y, COLUMN_WIDTH);
    battery12vText.setup(TypedText(T_WC_VALUE_L), columnX(0), ROW1_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    mcuTempText.setup(TypedText(T_WC_VALUE_L), columnX(1), ROW1_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    sdStateText.setup(TypedText(T_WC_VALUE_L), columnX(2), ROW1_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    sdErrorsText.setup(TypedText(T_WC_VALUE_L), columnX(3), ROW1_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    add(battery12vText);
    add(mcuTempText);
    add(sdStateText);
    add(sdErrorsText);
    showDashes(battery12vText);
    showDashes(mcuTempText);

    addLabel(T_LBL_SD_HINT, MARGIN, HINT_Y, SCREEN_WIDTH - 2 * MARGIN).setColor(color(RGB_ACCENT));

    setupGps();
}

void SystemPage::setupGps()
{
    addLabel(T_LBL_GPS, columnX(0), GPS_LABEL_Y, 100);
    gpsFixBox.setPosition(columnX(0), GPS_VALUE_Y + 4, GPS_FIX_WIDTH, GPS_FIX_HEIGHT);
    add(gpsFixBox);
    gpsFixText.setTypedText(TypedText(T_LBL_GPS_FIX));
    gpsFixText.setPosition(columnX(0), GPS_VALUE_Y + 8, GPS_FIX_WIDTH, GPS_FIX_HEIGHT - 4);
    gpsFixText.setColor(color(RGB_BACKGROUND));
    add(gpsFixText);
    gpsNoFixText.setTypedText(TypedText(T_LBL_GPS_NO_FIX));
    gpsNoFixText.setPosition(columnX(0), GPS_VALUE_Y + 8, GPS_FIX_WIDTH, GPS_FIX_HEIGHT - 4);
    add(gpsNoFixText);
    setGpsFixState(GPS_STALE);

    addLabel(T_LBL_GPS_SPEED, columnX(1), GPS_LABEL_Y, COLUMN_WIDTH);
    addLabel(T_LBL_GPS_TIME, columnX(2), GPS_LABEL_Y, COLUMN_WIDTH);
    addLabel(T_LBL_GPS_DATE, columnX(3), GPS_LABEL_Y, COLUMN_WIDTH);
    gpsSpeedText.setup(TypedText(T_WC_VALUE_L), columnX(1), GPS_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    gpsTimeText.setup(TypedText(T_WC_VALUE_L), columnX(2), GPS_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    gpsDateText.setup(TypedText(T_WC_VALUE_L), columnX(3), GPS_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    add(gpsSpeedText);
    add(gpsTimeText);
    add(gpsDateText);

    addLabel(T_LBL_LATITUDE, MARGIN, POS_LABEL_Y, POS_WIDTH);
    addLabel(T_LBL_LONGITUDE, MARGIN + POS_WIDTH, POS_LABEL_Y, POS_WIDTH);
    addLabel(T_LBL_GPS_LOST, columnX(3), POS_LABEL_Y, COLUMN_WIDTH);
    latitudeText.setup(TypedText(T_WC_VALUE_L), MARGIN, POS_VALUE_Y, POS_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    longitudeText.setup(TypedText(T_WC_VALUE_L), MARGIN + POS_WIDTH, POS_VALUE_Y, POS_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    fixLossesText.setup(TypedText(T_WC_VALUE_L), columnX(3), POS_VALUE_Y, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
    add(latitudeText);
    add(longitudeText);
    add(fixLossesText);
}

void SystemPage::update(const DashboardData_t& data)
{
    updateAdc(data);
    updateVehicle(data);
    updateLogger(data.system);
    updateGps(data);
}

void SystemPage::updateAdc(const DashboardData_t& data)
{
    if (!data.fresh.b_adc_data_fresh)
    {
        showDashes(mcuTempText);
        return;
    }
    mcuTempText.showNumber(data.sensors.i32_mcu_temp_cC, 100, 1, " °C");
    mcuTempText.setRgb(RGB_TEXT);
}

void SystemPage::updateVehicle(const DashboardData_t& data)
{
    if (!data.fresh.b_vehicle_data_fresh)
    {
        showDashes(battery12vText);
        return;
    }
    battery12vText.showNumber((int32_t)data.sensors.ui32_battery_12v_mV, 1000, 2, " V");
    battery12vText.setRgb(RGB_TEXT);
}

void SystemPage::updateLogger(const DashboardSystem_t& system)
{
    if (system.b_recording)
    {
        if (!sdStateText.isShowing(SD_KEY_RECORDING))
        {
            sdStateText.showText(SD_KEY_RECORDING, "REC");
        }
        sdStateText.setRgb(RGB_DANGER);
    }
    else if (system.b_record_armed)
    {
        if (!sdStateText.isShowing(SD_KEY_WAITING))
        {
            sdStateText.showText(SD_KEY_WAITING, "NO CARD");  // armed, logger not running
        }
        sdStateText.setRgb(RGB_WARNING);
    }
    else
    {
        if (!sdStateText.isShowing(SD_KEY_OFF))
        {
            sdStateText.showText(SD_KEY_OFF, "OFF");
        }
        sdStateText.setRgb(RGB_LABEL);
    }

    // Both counters in one text; the key changes whenever either changes.
    const int32_t key = (int32_t)(system.ui32_sd_dropped_records * 256u + system.ui8_sd_write_errors);
    if (!sdErrorsText.isShowing(key))
    {
        char text[24];
        snprintf(text, sizeof(text), "%u / %lu", system.ui8_sd_write_errors,
                 (unsigned long)system.ui32_sd_dropped_records);
        sdErrorsText.showText(key, text);
    }
    const bool problems = (system.ui8_sd_write_errors != 0u) || (system.ui32_sd_dropped_records != 0u);
    sdErrorsText.setRgb(problems ? RGB_WARNING : RGB_TEXT);
}

void SystemPage::updateGps(const DashboardData_t& data)
{
    if (!data.fresh.b_gps_data_fresh)
    {
        setGpsFixState(GPS_STALE);
        showDashes(gpsSpeedText);
        showDashes(gpsTimeText);
        showDashes(gpsDateText);
        showDashes(latitudeText);
        showDashes(longitudeText);
        showDashes(fixLossesText);
        return;
    }
    const DashboardGps_t& gps = data.gps;
    setGpsFixState(gps.b_fix_valid ? GPS_FIX : GPS_NO_FIX);
    updateGpsClock(gps);
    updateGpsPosition(gps);

    fixLossesText.showNumber((int32_t)gps.ui32_lost_fix_count, 1, 0, "");
    fixLossesText.setRgb(gps.ui32_lost_fix_count != 0u ? RGB_WARNING : RGB_TEXT);
}

void SystemPage::updateGpsClock(const DashboardGps_t& gps)
{
    const int32_t timeKey = gps.ui8_hour * 3600 + gps.ui8_minute * 60 + gps.ui8_second;
    if (!gpsTimeText.isShowing(timeKey))
    {
        char text[16];
        snprintf(text, sizeof(text), "%02u:%02u:%02u", gps.ui8_hour, gps.ui8_minute, gps.ui8_second);
        gpsTimeText.showText(timeKey, text);
    }
    gpsTimeText.setRgb(RGB_TEXT);

    if (gps.ui16_year == 0u)
    {
        // No RMC date yet
        if (!gpsDateText.isShowing(NO_DATA_KEY))
        {
            gpsDateText.showText(NO_DATA_KEY, DashboardFormat::DASHES);
        }
        gpsDateText.setRgb(RGB_STALE);
        return;
    }
    const int32_t dateKey = (int32_t)gps.ui16_year * 10000 + gps.ui8_month * 100 + gps.ui8_day;
    if (!gpsDateText.isShowing(dateKey))
    {
        char text[20];
        snprintf(text, sizeof(text), "%02u/%02u/%04u", gps.ui8_day, gps.ui8_month, gps.ui16_year);
        gpsDateText.showText(dateKey, text);
    }
    gpsDateText.setRgb(RGB_TEXT);
}

void SystemPage::updateGpsPosition(const DashboardGps_t& gps)
{
    if (!gps.b_fix_valid)
    {
        // No fix: speed and position are not readings
        showDashes(gpsSpeedText);
        showDashes(latitudeText);
        showDashes(longitudeText);
        return;
    }
    gpsSpeedText.showNumber(gps.i32_vel_kmh_x1000, 1000, 1, " km/h");
    gpsSpeedText.setRgb(RGB_TEXT);

    char text[24];
    if (!latitudeText.isShowing(gps.i32_latitude_udeg))
    {
        DashboardFormat::coordinate(text, sizeof(text), gps.i32_latitude_udeg, true);
        latitudeText.showText(gps.i32_latitude_udeg, text);
    }
    latitudeText.setRgb(RGB_TEXT);
    if (!longitudeText.isShowing(gps.i32_longitude_udeg))
    {
        DashboardFormat::coordinate(text, sizeof(text), gps.i32_longitude_udeg, false);
        longitudeText.showText(gps.i32_longitude_udeg, text);
    }
    longitudeText.setRgb(RGB_TEXT);
}

void SystemPage::setGpsFixState(int state)
{
    if (state == gpsFixState)
    {
        return;
    }
    gpsFixState = state;

    uint32_t boxRgb = RGB_TRACK;
    uint32_t textRgb = RGB_STALE;
    if (state == GPS_FIX)
    {
        boxRgb = RGB_OK;
    }
    else if (state == GPS_NO_FIX)
    {
        boxRgb = RGB_WARNING;
        textRgb = RGB_BACKGROUND;
    }
    gpsFixBox.setColor(color(boxRgb));
    gpsNoFixText.setColor(color(textRgb));
    gpsFixText.setVisible(state == GPS_FIX);
    gpsNoFixText.setVisible(state != GPS_FIX);
    gpsFixBox.invalidate();
}
