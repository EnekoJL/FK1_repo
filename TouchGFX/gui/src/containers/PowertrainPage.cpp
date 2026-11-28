#include <gui/containers/PowertrainPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <texts/TextKeysAndLanguages.hpp>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
const int16_t COLUMN_WIDTH = 192;
const int16_t ROW_STEP = 100;
const int16_t LABEL_Y = 8;
const int16_t VALUE_DY = 22;
const int16_t VALUE_HEIGHT = 42;

/* Cell index = row * 4 + column. Everything from the Sevcon (powertrain domain). */
enum Cell
{
    ID_TARGET, ID_ACTUAL, IQ_TARGET, IQ_ACTUAL,
    UD, UQ, MOTOR_IRMS, MOTOR_TEMP,
    INV_VOLTAGE, INV_CURRENT, TORQUE_DEMAND, TORQUE_ACTUAL,
    HEATSINK_TEMP, POWER, THROTTLE
};

const TypedTextId LABEL_IDS[] = {
    T_LBL_ID_TARGET, T_LBL_ID, T_LBL_IQ_TARGET, T_LBL_IQ,
    T_LBL_UD, T_LBL_UQ, T_LBL_MOTOR_IRMS, T_LBL_MOTOR_TEMP,
    T_LBL_INV_VOLTAGE, T_LBL_INV_CURRENT, T_LBL_TORQUE_DEMAND, T_LBL_TORQUE_ACTUAL,
    T_LBL_INV_TEMP, T_LBL_POWER, T_LBL_THROTTLE
};

void showDashes(ValueText& text)
{
    text.showDashes();
    text.setRgb(RGB_STALE);
}

void showValue(ValueText& text, int32_t value, int32_t divisor, uint8_t decimals, const char* unit)
{
    text.showNumber(value, divisor, decimals, unit);
    text.setRgb(RGB_TEXT);
}
} // namespace

PowertrainPage::PowertrainPage()
{
}

void PowertrainPage::setup()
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

void PowertrainPage::showStale()
{
    for (int i = 0; i < VALUE_COUNT; i++)
    {
        showDashes(values[i]);
    }
}

void PowertrainPage::update(const DashboardData_t& data)
{
    if (!data.fresh.b_powertrain_data_fresh)
    {
        showStale();
        return;
    }
    const DashboardPowertrain_t& pt = data.powertrain;
    showValue(values[ID_TARGET], pt.i32_target_id_mA, 1000, 1, " A");
    showValue(values[ID_ACTUAL], pt.i32_id_mA, 1000, 1, " A");
    showValue(values[IQ_TARGET], pt.i32_target_iq_mA, 1000, 1, " A");
    showValue(values[IQ_ACTUAL], pt.i32_iq_mA, 1000, 1, " A");
    showValue(values[UD], pt.i32_ud_mV, 1000, 1, " V");
    showValue(values[UQ], pt.i32_uq_mV, 1000, 1, " V");
    showValue(values[MOTOR_IRMS], pt.i32_motor_current_rms_mA, 1000, 0, " A");
    values[MOTOR_TEMP].showNumber(pt.i32_motor_temp_cC, 100, 0, " °C");
    values[MOTOR_TEMP].setRgb(DashboardFormat::rgbForMotorTemp(pt.i32_motor_temp_cC));
    showValue(values[INV_VOLTAGE], (int32_t)pt.ui32_battery_voltage_mV, 1000, 1, " V");
    showValue(values[INV_CURRENT], pt.i32_inverter_battery_current_mA, 1000, 1, " A");
    showValue(values[TORQUE_DEMAND], pt.i32_torque_demand_mNm, 1000, 1, " Nm");
    showValue(values[TORQUE_ACTUAL], pt.i32_actual_torque_mNm, 1000, 1, " Nm");
    if (DashboardFormat::isTempValid(pt.i32_heatsink_temp_cC))
    {
        values[HEATSINK_TEMP].showNumber(pt.i32_heatsink_temp_cC, 100, 1, " °C");
        values[HEATSINK_TEMP].setRgb(DashboardFormat::rgbForHeatsinkTemp(pt.i32_heatsink_temp_cC));
    }
    else
    {
        showDashes(values[HEATSINK_TEMP]);
    }
    int32_t power_W = 0;
    (void)DashboardFormat::computePackPower_W(data, power_W);   // fresh: checked above
    showValue(values[POWER], power_W, 1000, 1, " kW");
    showValue(values[THROTTLE], pt.i16_throttle_percent_x10, 10, 0, " %");
}
