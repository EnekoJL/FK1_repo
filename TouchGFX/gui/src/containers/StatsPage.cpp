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
const int16_t ROW_STEP = 80;
const int16_t LABEL_Y = 6;
const int16_t VALUE_DY = 22;
const int16_t VALUE_HEIGHT = 42;

/* Cell index = row * 4 + column. Rows: battery voltages, temperatures,
 * ride, currents / power, motor currents + 12 V + BMS_OK. */
enum Cell
{
    PACK_V_MAX, PACK_V_MIN, CELL_MAX, CELL_MIN,
    PACK_TEMP_MAX, MOTOR_TEMP_MAX, INV_TEMP_MAX, CELL_DELTA_MAX,
    SPEED_MAX, RPM_MAX, TORQUE_MAX, MOTOR_I_MAX,
    BATT_I_MAX, REGEN_I_MAX, POWER_MAX, REGEN_P_MAX,
    ID_PEAK, IQ_PEAK, V12_MIN, BMS_OPENS
};

const TypedTextId LABEL_IDS[] = {
    T_LBL_MAX_PACK_V, T_LBL_MIN_PACK_V, T_LBL_MAX_CELL, T_LBL_MIN_CELL,
    T_LBL_MAX_PACK_TEMP, T_LBL_MAX_MOTOR_TEMP, T_LBL_MAX_INV_TEMP, T_LBL_MAX_CELL_DELTA,
    T_LBL_MAX_SPEED, T_LBL_MAX_RPM, T_LBL_MAX_TORQUE, T_LBL_MAX_MOTOR_I,
    T_LBL_MAX_BATT_I, T_LBL_MAX_REGEN_I, T_LBL_MAX_POWER, T_LBL_MAX_REGEN_P,
    T_LBL_MAX_ID, T_LBL_MAX_IQ, T_LBL_MIN_12V, T_LBL_BMS_OPENS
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
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);
    for (int i = 0; i < VALUE_COUNT; i++)
    {
        const int16_t x = MARGIN + (i % COLUMNS) * COLUMN_WIDTH;
        const int16_t y = LABEL_Y + (i / COLUMNS) * ROW_STEP;
        labels[i].setTypedText(TypedText(LABEL_IDS[i]));
        labels[i].setPosition(x, y, COLUMN_WIDTH - 8, 26);
        labels[i].setColor(color(RGB_LABEL));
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
    updateRide(peaks);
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
    showPeakWithId(values[PACK_TEMP_MAX], peaks.pack_temp_max_cC, 100, 1, " °C",
                   rgbIfValid(peaks.pack_temp_max_cC, DashboardFormat::rgbForCellTemp));
    showPeak(values[MOTOR_TEMP_MAX], peaks.motor_temp_max_cC, 100, 0, " °C",
             rgbIfValid(peaks.motor_temp_max_cC, DashboardFormat::rgbForMotorTemp));
    showPeak(values[INV_TEMP_MAX], peaks.heatsink_temp_max_cC, 100, 0, " °C",
             rgbIfValid(peaks.heatsink_temp_max_cC, DashboardFormat::rgbForHeatsinkTemp));
    showPeak(values[CELL_DELTA_MAX], peaks.cell_delta_max_mV, 1, 0, " mV");
}

void StatsPage::updateRide(const DashboardPeaks_t& peaks)
{
    showPeak(values[SPEED_MAX], peaks.speed_max_kmh_x1000, 1000, 0, " km/h");
    showPeak(values[RPM_MAX], peaks.rpm_max, 1, 0, "", rgbIfValid(peaks.rpm_max, DashboardFormat::rgbForRpm));
    showPeak(values[TORQUE_MAX], peaks.torque_max_mNm, 1000, 1, " Nm");
    showPeak(values[MOTOR_I_MAX], peaks.motor_current_max_mA, 1000, 0, " A");
}

void StatsPage::updateCurrents(const DashboardPeaks_t& peaks)
{
    showPeak(values[BATT_I_MAX], peaks.battery_current_max_mA, 1000, 1, " A");
    showPeak(values[REGEN_I_MAX], peaks.regen_current_max_mA, 1000, 1, " A");
    showPeak(values[POWER_MAX], peaks.power_max_W, 1000, 1, " kW");
    showPeak(values[REGEN_P_MAX], peaks.regen_power_max_W, 1000, 1, " kW");
    showPeak(values[ID_PEAK], peaks.id_peak_mA, 1000, 1, " A");
    showPeak(values[IQ_PEAK], peaks.iq_peak_mA, 1000, 1, " A");
    showPeak(values[V12_MIN], peaks.battery_12v_min_mV, 1000, 2, " V");
    values[BMS_OPENS].showNumber((int32_t)peaks.ui32_bms_ok_open_count, 1, 0, "");
    values[BMS_OPENS].setRgb(peaks.ui32_bms_ok_open_count != 0u ? RGB_DANGER : RGB_TEXT);
}
