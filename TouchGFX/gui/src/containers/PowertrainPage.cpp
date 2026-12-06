#include <gui/containers/PowertrainPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <texts/TextKeysAndLanguages.hpp>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
/* One row per group, same colours and grid as MAX (user, 2026-12-06):
 * rider first (pink), then battery (blue), temperatures (violet) and the
 * Sevcon dq control (teal, two rows). */
enum Group
{
    GROUP_MOTOR, GROUP_BATTERY, GROUP_TEMPERATURES, GROUP_DQ
};
const uint32_t GROUP_RGB[] = {
    RGB_GROUP_MOTOR,
    RGB_GROUP_BATTERY,
    RGB_GROUP_TEMPERATURES,
    RGB_GROUP_CURRENTS
};
const uint8_t GROUP_FIRST_ROW[] = {0, 1, 2, 3};
const uint8_t GROUP_ROWS[] = {1, 1, 1, 2};

/* Everything from the Sevcon (powertrain domain). Order = LAYOUT order. */
enum Cell
{
    THROTTLE, TORQUE_DEMAND, TORQUE_ACTUAL, MOTOR_IRMS,
    INV_VOLTAGE, INV_CURRENT, POWER,
    MOTOR_TEMP, HEATSINK_TEMP,
    ID_TARGET, ID_ACTUAL, IQ_TARGET, IQ_ACTUAL,
    UD, UQ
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
    {T_LBL_THROTTLE,       0, 0, GROUP_MOTOR},
    {T_LBL_TORQUE_DEMAND,  0, 1, GROUP_MOTOR},
    {T_LBL_TORQUE_ACTUAL,  0, 2, GROUP_MOTOR},
    {T_LBL_MOTOR_IRMS,     0, 3, GROUP_MOTOR},
    {T_LBL_INV_VOLTAGE,    1, 0, GROUP_BATTERY},
    {T_LBL_INV_CURRENT,    1, 1, GROUP_BATTERY},
    {T_LBL_POWER,          1, 2, GROUP_BATTERY},
    {T_LBL_MOTOR_TEMP,     2, 0, GROUP_TEMPERATURES},
    {T_LBL_INV_TEMP,       2, 1, GROUP_TEMPERATURES},
    {T_LBL_ID_TARGET,      3, 0, GROUP_DQ},
    {T_LBL_ID,             3, 1, GROUP_DQ},
    {T_LBL_IQ_TARGET,      3, 2, GROUP_DQ},
    {T_LBL_IQ,             3, 3, GROUP_DQ},
    {T_LBL_UD,             4, 0, GROUP_DQ},
    {T_LBL_UQ,             4, 1, GROUP_DQ}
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
    static_assert(sizeof(LAYOUT) / sizeof(LAYOUT[0]) == VALUE_COUNT, "one LAYOUT row per value");
    static_assert(sizeof(GROUP_RGB) / sizeof(GROUP_RGB[0]) == GROUP_COUNT, "one colour per group");
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);
    for (int g = 0; g < GROUP_COUNT; g++)
    {
        const int16_t y = (int16_t)(GROUP_FIRST_ROW[g] * GRID_ROW_STEP + GRID_STRIPE_Y);
        const int16_t height = (int16_t)((GROUP_ROWS[g] - 1) * GRID_ROW_STEP + GRID_STRIPE_BOTTOM - GRID_STRIPE_Y);
        stripes[g].setPosition(GRID_STRIPE_X, y, GRID_STRIPE_WIDTH, height);
        stripes[g].setColor(color(GROUP_RGB[g]));
        add(stripes[g]);
    }
    for (int i = 0; i < VALUE_COUNT; i++)
    {
        const CellLayout& cell = LAYOUT[i];
        const int16_t x = (int16_t)(MARGIN + cell.column * GRID_COLUMN_WIDTH);
        const int16_t y = (int16_t)(GRID_LABEL_Y + cell.row * GRID_ROW_STEP);
        labels[i].setTypedText(TypedText(cell.label));
        labels[i].setPosition(x, y, GRID_COLUMN_WIDTH - 8, 26);
        labels[i].setColor(color(GROUP_RGB[cell.group]));
        add(labels[i]);
        values[i].setup(TypedText(T_WC_VALUE_L), x, y + GRID_VALUE_DY, GRID_COLUMN_WIDTH - 10, GRID_VALUE_HEIGHT, RGB_STALE);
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
    showValue(values[THROTTLE], pt.i16_throttle_percent_x10, 10, 0, " %");
    showValue(values[TORQUE_DEMAND], pt.i32_torque_demand_mNm, 1000, 1, " Nm");
    showValue(values[TORQUE_ACTUAL], pt.i32_actual_torque_mNm, 1000, 1, " Nm");
    showValue(values[MOTOR_IRMS], pt.i32_motor_current_rms_mA, 1000, 0, " A");

    showValue(values[INV_VOLTAGE], (int32_t)pt.ui32_battery_voltage_mV, 1000, 1, " V");
    showValue(values[INV_CURRENT], pt.i32_inverter_battery_current_mA, 1000, 1, " A");
    int32_t power_W = 0;
    (void)DashboardFormat::computePackPower_W(data, power_W);   // fresh: checked above
    showValue(values[POWER], power_W, 1000, 1, " kW");

    values[MOTOR_TEMP].showNumber(pt.i32_motor_temp_cC, 100, 0, " °C");
    values[MOTOR_TEMP].setRgb(DashboardFormat::rgbForMotorTemp(pt.i32_motor_temp_cC));
    if (DashboardFormat::isTempValid(pt.i32_heatsink_temp_cC))
    {
        values[HEATSINK_TEMP].showNumber(pt.i32_heatsink_temp_cC, 100, 1, " °C");
        values[HEATSINK_TEMP].setRgb(DashboardFormat::rgbForHeatsinkTemp(pt.i32_heatsink_temp_cC));
    }
    else
    {
        showDashes(values[HEATSINK_TEMP]);
    }

    showValue(values[ID_TARGET], pt.i32_target_id_mA, 1000, 1, " A");
    showValue(values[ID_ACTUAL], pt.i32_id_mA, 1000, 1, " A");
    showValue(values[IQ_TARGET], pt.i32_target_iq_mA, 1000, 1, " A");
    showValue(values[IQ_ACTUAL], pt.i32_iq_mA, 1000, 1, " A");
    showValue(values[UD], pt.i32_ud_mV, 1000, 1, " V");
    showValue(values[UQ], pt.i32_uq_mV, 1000, 1, " V");
}
