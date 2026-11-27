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

/* Cell index = row * 4 + column. Rows 0..2: inverter (powertrain domain), row 3: IVT-S. */
enum Cell
{
    ID_TARGET, ID_ACTUAL, IQ_TARGET, IQ_ACTUAL,
    UD, UQ, MOTOR_IRMS, MOTOR_TEMP,
    INV_VOLTAGE, INV_CURRENT, TORQUE_DEMAND, TORQUE_ACTUAL,
    IVT_CURRENT, IVT_CHARGE, IVT_TEMP, IVT_LOST
};

const TypedTextId LABEL_IDS[] = {
    T_LBL_ID_TARGET, T_LBL_ID, T_LBL_IQ_TARGET, T_LBL_IQ,
    T_LBL_UD, T_LBL_UQ, T_LBL_MOTOR_IRMS, T_LBL_MOTOR_TEMP,
    T_LBL_INV_VOLTAGE, T_LBL_INV_CURRENT, T_LBL_TORQUE_DEMAND, T_LBL_TORQUE_ACTUAL,
    T_LBL_IVT_CURRENT, T_LBL_IVT_CHARGE, T_LBL_IVT_SHUNT, T_LBL_IVT_LOST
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

void PowertrainPage::update(const DashboardData_t& data)
{
    updateInverter(data);
    updateIvt(data);
}

void PowertrainPage::updateInverter(const DashboardData_t& data)
{
    if (!data.fresh.b_powertrain_data_fresh)
    {
        for (int i = 0; i < INVERTER_ROWS * COLUMNS; i++)
        {
            showDashes(values[i]);
        }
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
}

void PowertrainPage::updateIvt(const DashboardData_t& data)
{
    if (!data.fresh.b_pack_current_fresh)
    {
        for (int i = IVT_CURRENT; i <= IVT_LOST; i++)
        {
            showDashes(values[i]);
        }
        return;
    }
    const DashboardPackCurrent_t& ivt = data.pack_current;
    if (ivt.b_result_invalid)
    {
        showDashes(values[IVT_CURRENT]);  // the sensor says the value is not valid
    }
    else
    {
        showValue(values[IVT_CURRENT], ivt.i32_pack_current_mA, 1000, 1, " A");
    }
    showValue(values[IVT_CHARGE], ivt.i32_charge_As, 3600, 2, " Ah");
    if (DashboardFormat::isTempValid(ivt.i16_sensor_temp_cC))
    {
        showValue(values[IVT_TEMP], ivt.i16_sensor_temp_cC, 100, 1, " °C");
    }
    else
    {
        showDashes(values[IVT_TEMP]);
    }
    values[IVT_LOST].showNumber((int32_t)ivt.ui32_frames_lost, 1, 0, "");
    values[IVT_LOST].setRgb(ivt.ui32_frames_lost != 0u ? RGB_WARNING : RGB_TEXT);
}
