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
const int16_t VALUE_HEIGHT = 42;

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
    : labelCount(0)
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
}

void SystemPage::update(const DashboardData_t& data)
{
    updateAdc(data);
    updateVehicle(data);
    updateLogger(data.system);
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
