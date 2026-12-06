#include <gui/containers/StatsPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
const int16_t COLUMN_WIDTH = 192;
const int16_t ROW_STEP = 83;          // 5 rows in PAGE_HEIGHT (416 px)
const int16_t LABEL_Y = 6;
const int16_t VALUE_DY = 22;
const int16_t VALUE_HEIGHT = 42;
const int16_t STRIPE_X = 4;
const int16_t STRIPE_WIDTH = 6;
const int16_t STRIPE_Y = 8;           // from the label top ...
const int16_t STRIPE_BOTTOM = 70;     // ... to the value bottom of the group's last row

/* Groups, one colour each (stripe + labels). Not green / amber / red: those
 * mean OK / warning / danger on the values. */
enum Group
{
    GROUP_BATTERY, GROUP_TEMPERATURES, GROUP_MOTOR, GROUP_CURRENTS
};
const uint32_t GROUP_RGB[] = {
    0x4A8CFF,   // battery: blue
    0xB070FF,   // temperatures: violet
    0xFF6EB4,   // motor (GPS speed, rpm, torque, power): pink
    0x2DD4BF    // currents: teal
};
const uint8_t GROUP_FIRST_ROW[] = {0, 2, 3, 4};
const uint8_t GROUP_ROWS[] = {2, 1, 1, 1};

enum Cell
{
    PACK_V_MAX, PACK_V_MIN, CELL_MAX, CELL_MIN,
    CELL_DELTA_MAX, V12_MIN,
    PACK_TEMP_MAX, MOTOR_TEMP_MAX, INV_TEMP_MAX,
    SPEED_MAX, RPM_MAX, TORQUE_MAX, POWER_MAX,
    BATT_I_MAX, REGEN_I_MAX, ID_PEAK, IQ_PEAK
};

struct CellLayout
{
    TypedTextId label;
    uint8_t row;
    uint8_t column;
    Group group;
};

/* Indexed by Cell. */
const CellLayout LAYOUT[] = {
    {T_LBL_MAX_PACK_V,     0, 0, GROUP_BATTERY},
    {T_LBL_MIN_PACK_V,     0, 1, GROUP_BATTERY},
    {T_LBL_MAX_CELL,       0, 2, GROUP_BATTERY},
    {T_LBL_MIN_CELL,       0, 3, GROUP_BATTERY},
    {T_LBL_MAX_CELL_DELTA, 1, 0, GROUP_BATTERY},
    {T_LBL_MIN_12V,        1, 1, GROUP_BATTERY},
    {T_LBL_MAX_PACK_TEMP,  2, 0, GROUP_TEMPERATURES},
    {T_LBL_MAX_MOTOR_TEMP, 2, 1, GROUP_TEMPERATURES},
    {T_LBL_MAX_INV_TEMP,   2, 2, GROUP_TEMPERATURES},
    {T_LBL_MAX_SPEED,      3, 0, GROUP_MOTOR},
    {T_LBL_MAX_RPM,        3, 1, GROUP_MOTOR},
    {T_LBL_MAX_TORQUE,     3, 2, GROUP_MOTOR},
    {T_LBL_MAX_POWER,      3, 3, GROUP_MOTOR},
    {T_LBL_MAX_BATT_I,     4, 0, GROUP_CURRENTS},
    {T_LBL_MAX_REGEN_I,    4, 1, GROUP_CURRENTS},
    {T_LBL_MAX_ID,         4, 2, GROUP_CURRENTS},
    {T_LBL_MAX_IQ,         4, 3, GROUP_CURRENTS}
};

/** Shows the peak (value / divisor + unit) in white or in rgb, "---" if not seen yet. */
void showPeak(ValueText& text, const DashboardPeak_t& peak, int32_t divisor, uint8_t decimals, const char* unit,
              uint32_t rgb = RGB_TEXT)
{
    if (!peak.b_valid)
    {
        text.showDashes();
        text.setRgb(RGB_STALE);
        return;
    }
    text.showNumber(peak.i32_value, divisor, decimals, unit);
    text.setRgb(rgb);
}

/** Same with "#n" after it (1-based cell / NTC number). */
void showPeakWithId(ValueText& text, const DashboardPeak_t& peak, int32_t divisor, uint8_t decimals,
                    const char* unit, uint32_t rgb)
{
    if (!peak.b_valid)
    {
        text.showDashes();
        text.setRgb(RGB_STALE);
        return;
    }
    const int32_t key = peak.i32_value * 64 + peak.ui8_id;
    if (!text.isShowing(key))
    {
        char number[20];
        char line[28];
        DashboardFormat::fixedPoint(number, sizeof(number), peak.i32_value, divisor, decimals, unit);
        snprintf(line, sizeof(line), "%s #%u", number, (unsigned)peak.ui8_id + 1u);
        text.showText(key, line);
    }
    text.setRgb(rgb);
}

uint32_t rgbIfValid(const DashboardPeak_t& peak, uint32_t (*rgbFor)(int32_t))
{
    return peak.b_valid ? rgbFor(peak.i32_value) : RGB_TEXT;
}
} // namespace

StatsPage::StatsPage()
{
}

void StatsPage::setup()
{
    static_assert(sizeof(LAYOUT) / sizeof(LAYOUT[0]) == VALUE_COUNT, "one LAYOUT row per value");
    static_assert(sizeof(GROUP_RGB) / sizeof(GROUP_RGB[0]) == GROUP_COUNT, "one colour per group");
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);
    for (int g = 0; g < GROUP_COUNT; g++)
    {
        const int16_t y = (int16_t)(GROUP_FIRST_ROW[g] * ROW_STEP + STRIPE_Y);
        const int16_t height = (int16_t)((GROUP_ROWS[g] - 1) * ROW_STEP + STRIPE_BOTTOM - STRIPE_Y);
        stripes[g].setPosition(STRIPE_X, y, STRIPE_WIDTH, height);
        stripes[g].setColor(color(GROUP_RGB[g]));
        add(stripes[g]);
    }
    for (int i = 0; i < VALUE_COUNT; i++)
    {
        const CellLayout& cell = LAYOUT[i];
        const int16_t x = (int16_t)(MARGIN + cell.column * COLUMN_WIDTH);
        const int16_t y = (int16_t)(LABEL_Y + cell.row * ROW_STEP);
        labels[i].setTypedText(TypedText(cell.label));
        labels[i].setPosition(x, y, COLUMN_WIDTH - 8, 26);
        labels[i].setColor(color(GROUP_RGB[cell.group]));
        add(labels[i]);
        values[i].setup(TypedText(T_WC_VALUE_L), x, y + VALUE_DY, COLUMN_WIDTH - 10, VALUE_HEIGHT, RGB_STALE);
        values[i].showDashes();
        add(values[i]);
    }
}

void StatsPage::update(const DashboardData_t& data)
{
    const DashboardPeaks_t& peaks = data.peaks;
    updateBattery(peaks);
    updateTemperatures(peaks);
    updateMotor(peaks);
    updateCurrents(peaks);
}

void StatsPage::updateBattery(const DashboardPeaks_t& peaks)
{
    showPeak(values[PACK_V_MAX], peaks.pack_voltage_max_mV, 1000, 1, " V",
             rgbIfValid(peaks.pack_voltage_max_mV, DashboardFormat::rgbForPackVoltage));
    showPeak(values[PACK_V_MIN], peaks.pack_voltage_min_mV, 1000, 1, " V",
             rgbIfValid(peaks.pack_voltage_min_mV, DashboardFormat::rgbForPackVoltage));
    showPeakWithId(values[CELL_MAX], peaks.cell_max_mV, 1000, 3, " V",
                   rgbIfValid(peaks.cell_max_mV, DashboardFormat::rgbForCellVoltage));
    showPeakWithId(values[CELL_MIN], peaks.cell_min_mV, 1000, 3, " V",
                   rgbIfValid(peaks.cell_min_mV, DashboardFormat::rgbForCellVoltage));
    showPeak(values[CELL_DELTA_MAX], peaks.cell_delta_max_mV, 1, 0, " mV");
    showPeak(values[V12_MIN], peaks.battery_12v_min_mV, 1000, 2, " V",
             rgbIfValid(peaks.battery_12v_min_mV, DashboardFormat::rgbFor12v));
}

void StatsPage::updateTemperatures(const DashboardPeaks_t& peaks)
{
    showPeakWithId(values[PACK_TEMP_MAX], peaks.pack_temp_max_cC, 100, 1, " °C",
                   rgbIfValid(peaks.pack_temp_max_cC, DashboardFormat::rgbForCellTemp));
    showPeak(values[MOTOR_TEMP_MAX], peaks.motor_temp_max_cC, 100, 0, " °C",
             rgbIfValid(peaks.motor_temp_max_cC, DashboardFormat::rgbForMotorTemp));
    showPeak(values[INV_TEMP_MAX], peaks.heatsink_temp_max_cC, 100, 0, " °C",
             rgbIfValid(peaks.heatsink_temp_max_cC, DashboardFormat::rgbForHeatsinkTemp));
}

void StatsPage::updateMotor(const DashboardPeaks_t& peaks)
{
    showPeak(values[SPEED_MAX], peaks.speed_max_kmh_x1000, 1000, 0, " km/h");
    showPeak(values[RPM_MAX], peaks.rpm_max, 1, 0, "", rgbIfValid(peaks.rpm_max, DashboardFormat::rgbForRpm));
    showPeak(values[TORQUE_MAX], peaks.torque_max_mNm, 1000, 1, " Nm");
    showPeak(values[POWER_MAX], peaks.power_max_W, 1000, 1, " kW");
}

void StatsPage::updateCurrents(const DashboardPeaks_t& peaks)
{
    showPeak(values[BATT_I_MAX], peaks.battery_current_max_mA, 1000, 1, " A");
    showPeak(values[REGEN_I_MAX], peaks.regen_current_max_mA, 1000, 1, " A");
    showPeak(values[ID_PEAK], peaks.id_peak_mA, 1000, 1, " A");
    showPeak(values[IQ_PEAK], peaks.iq_peak_mA, 1000, 1, " A");
}
