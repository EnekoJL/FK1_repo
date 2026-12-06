#include <gui/containers/RidePage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
/* Dial centred on the screen (x 146..654), touching the top of the page
 * (torque bar removed; short right-column labels, user 2026-12-06). */
const int16_t GAUGE_CENTER_X = SCREEN_WIDTH / 2;
const int16_t GAUGE_CENTER_Y = 256;
const int16_t RIGHT_COLUMN_WIDTH = 120;
const int16_t RIGHT_COLUMN_X = SCREEN_WIDTH - MARGIN - RIGHT_COLUMN_WIDTH;
const int16_t THROTTLE_BAR_Y = 84;
const int16_t THROTTLE_BAR_HEIGHT = 296;
const int16_t THROTTLE_REGEN_PIXELS = 100;  // throttle bar: 100 px regen, 196 px drive
} // namespace

RidePage::RidePage()
    : shiftFrameOn(false), powertrainFresh(false), tickCount(0)
{
}

void RidePage::setupLabel(TextArea& label, TypedTextId textId, int16_t x, int16_t y, int16_t width, uint32_t rgb)
{
    label.setTypedText(TypedText(textId));
    label.setPosition(x, y, width, 26);
    label.setColor(color(rgb));
    add(label);
}

void RidePage::setup()
{
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);

    gauge.setup(GAUGE_CENTER_X, GAUGE_CENTER_Y);
    add(gauge);
    // rpm / speed boxes relative to the dial centre, scaled with the dial
    rpmText.setup(TypedText(T_WC_RPM), GAUGE_CENTER_X - 128, GAUGE_CENTER_Y - 95, 256, 135, RGB_TEXT);
    add(rpmText);
    setupLabel(rpmUnit, T_UNIT_RPM, GAUGE_CENTER_X - 50, GAUGE_CENTER_Y + 35, 100, RGB_LABEL);
    speedText.setup(TypedText(T_WC_SPEED), GAUGE_CENTER_X - 105, GAUGE_CENTER_Y + 58, 210, 84, RGB_TEXT);
    add(speedText);
    setupLabel(speedUnit, T_UNIT_KMH, GAUGE_CENTER_X - 50, GAUGE_CENTER_Y + 133, 100, RGB_LABEL);

    // Throttle: % under its label, bar below, REGEN under the bar
    setupLabel(throttleLabel, T_LBL_THROTTLE, MARGIN, 8, 150, RGB_LABEL);
    throttleText.setup(TypedText(T_WC_VALUE_L), MARGIN, 30, 100, 42, RGB_TEXT);
    add(throttleText);
    throttleBar.setup(28, THROTTLE_BAR_Y, 44, THROTTLE_BAR_HEIGHT, Bar::VERTICAL,
                      DASH_THROTTLE_MIN_percent_x10, DASH_THROTTLE_MAX_percent_x10, THROTTLE_REGEN_PIXELS);
    add(throttleBar);
    setupLabel(regenLabel, T_LBL_REGEN, MARGIN, THROTTLE_BAR_Y + THROTTLE_BAR_HEIGHT + 6, 100, RGB_REGEN);

    setupLabel(batteryTempLabel, T_LBL_RIDE_BATTERY, RIGHT_COLUMN_X, 8, RIGHT_COLUMN_WIDTH, RGB_LABEL);
    batteryTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 32, RIGHT_COLUMN_WIDTH, 42, RGB_TEXT);
    add(batteryTempText);
    setupLabel(motorTempLabel, T_LBL_RIDE_MOTOR, RIGHT_COLUMN_X, 100, RIGHT_COLUMN_WIDTH, RGB_LABEL);
    motorTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 124, RIGHT_COLUMN_WIDTH, 42, RGB_TEXT);
    add(motorTempText);
    setupLabel(heatsinkTempLabel, T_LBL_RIDE_SEVCON, RIGHT_COLUMN_X, 192, RIGHT_COLUMN_WIDTH, RGB_LABEL);
    heatsinkTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 216, RIGHT_COLUMN_WIDTH, 42, RGB_TEXT);
    add(heatsinkTempText);
    setupLabel(battery12vLabel, T_LBL_RIDE_AUX, RIGHT_COLUMN_X, 284, RIGHT_COLUMN_WIDTH, RGB_LABEL);
    battery12vText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 308, RIGHT_COLUMN_WIDTH, 42, RGB_TEXT);
    add(battery12vText);

    setupShiftFrame();
    showPowertrainStale();
    speedText.showDashes();
    speedText.setRgb(RGB_STALE);
    batteryTempText.showDashes();
    batteryTempText.setRgb(RGB_STALE);
    battery12vText.showDashes();
    battery12vText.setRgb(RGB_STALE);
}

void RidePage::setupShiftFrame()
{
    shiftFrame[0].setPosition(0, 0, SCREEN_WIDTH, FRAME_THICKNESS);
    shiftFrame[1].setPosition(0, PAGE_HEIGHT - FRAME_THICKNESS, SCREEN_WIDTH, FRAME_THICKNESS);
    shiftFrame[2].setPosition(0, 0, FRAME_THICKNESS, PAGE_HEIGHT);
    shiftFrame[3].setPosition(SCREEN_WIDTH - FRAME_THICKNESS, 0, FRAME_THICKNESS, PAGE_HEIGHT);
    for (int i = 0; i < 4; i++)
    {
        shiftFrame[i].setColor(color(RGB_DANGER));
        shiftFrame[i].setVisible(false);
        add(shiftFrame[i]);
    }
}

void RidePage::update(const DashboardData_t& data)
{
    updatePowertrain(data);
    updateSpeed(data);
    updateBatteryTemp(data);
    update12v(data);
}

/** 12 V battery (PB1 divider, ADC task); "---" when the vehicle domain is stale. */
void RidePage::update12v(const DashboardData_t& data)
{
    if (!data.fresh.b_vehicle_data_fresh)
    {
        battery12vText.showDashes();
        battery12vText.setRgb(RGB_STALE);
        return;
    }
    const int32_t battery_12v_mV = (int32_t)data.sensors.ui32_battery_12v_mV;
    battery12vText.showNumber(battery_12v_mV, 1000, 2, " V");
    battery12vText.setRgb(DashboardFormat::rgbFor12v(battery_12v_mV));
}

/** Speed = GPS ground speed (the Sevcon no longer sends one); "---" without fix. */
void RidePage::updateSpeed(const DashboardData_t& data)
{
    if (data.fresh.b_gps_data_fresh && data.gps.b_fix_valid)
    {
        speedText.showNumber(data.gps.i32_vel_kmh_x1000, 1000, 0, "");
        speedText.setRgb(RGB_TEXT);
    }
    else
    {
        speedText.showDashes();
        speedText.setRgb(RGB_STALE);
    }
}

void RidePage::updatePowertrain(const DashboardData_t& data)
{
    if (!data.fresh.b_powertrain_data_fresh)
    {
        showPowertrainStale();
        return;
    }
    const DashboardPowertrain_t& powertrain = data.powertrain;
    powertrainFresh = true;
    gauge.setStale(false);
    gauge.setTargetRpm(powertrain.i32_inverter_rpm);

    const int32_t throttle = powertrain.i16_throttle_percent_x10;
    throttleBar.setValue(throttle, RGB_ACCENT, RGB_REGEN);
    throttleText.showNumber(throttle, 10, 0, " %");
    throttleText.setRgb(throttle < 0 ? RGB_REGEN : RGB_TEXT);

    updateTemperatures(powertrain);
}

void RidePage::updateTemperatures(const DashboardPowertrain_t& powertrain)
{
    if (DashboardFormat::isTempValid(powertrain.i32_motor_temp_cC))
    {
        motorTempText.showNumber(powertrain.i32_motor_temp_cC, 100, 0, " °C");
        motorTempText.setRgb(DashboardFormat::rgbForMotorTemp(powertrain.i32_motor_temp_cC));
    }
    else
    {
        motorTempText.showDashes();
        motorTempText.setRgb(RGB_STALE);
    }
    if (DashboardFormat::isTempValid(powertrain.i32_heatsink_temp_cC))
    {
        heatsinkTempText.showNumber(powertrain.i32_heatsink_temp_cC, 100, 0, " °C");
        heatsinkTempText.setRgb(DashboardFormat::rgbForHeatsinkTemp(powertrain.i32_heatsink_temp_cC));
    }
    else
    {
        heatsinkTempText.showDashes();
        heatsinkTempText.setRgb(RGB_STALE);
    }
}

void RidePage::showPowertrainStale()
{
    powertrainFresh = false;
    gauge.setStale(true);
    rpmText.showDashes();
    rpmText.setRgb(RGB_STALE);
    throttleBar.clear();
    throttleText.showDashes();
    throttleText.setRgb(RGB_STALE);
    motorTempText.showDashes();
    motorTempText.setRgb(RGB_STALE);
    heatsinkTempText.showDashes();
    heatsinkTempText.setRgb(RGB_STALE);
    setShiftFrame(false);
}

/** Hottest pack NTC, whole degC (its NTC number is on BATTERY and MAX). */
void RidePage::updateBatteryTemp(const DashboardData_t& data)
{
    const int16_t temp_cC = data.thermal.i16_max_cell_temp_cC;
    if (!data.fresh.b_bms_data_fresh || !DashboardFormat::isTempValid(temp_cC))
    {
        batteryTempText.showDashes();
        batteryTempText.setRgb(RGB_STALE);
        return;
    }
    batteryTempText.showNumber(temp_cC, 100, 0, " °C");
    batteryTempText.setRgb(DashboardFormat::rgbForCellTemp(temp_cC));
}

void RidePage::tick()
{
    gauge.tick();
    tickCount++;
    if (tickCount % RPM_TEXT_PERIOD_TICKS == 0)
    {
        updateRpmText();
    }
    updateShiftLight();
}

void RidePage::updateRpmText()
{
    if (!powertrainFresh)
    {
        return;
    }
    const int32_t shownRpm = gauge.getShownRpm();
    rpmText.showNumber((shownRpm + 5) / 10 * 10, 1, 0, "");  // 10 rpm steps: calmer digits
    rpmText.setRgb(shownRpm < DASH_RPM_NOMINAL_rpm ? RGB_TEXT : DashboardFormat::rgbForRpm(shownRpm));
}

void RidePage::updateShiftLight()
{
    const bool redZone = powertrainFresh && gauge.getShownRpm() >= DASH_RPM_MAX_rpm;
    if (!redZone)
    {
        setShiftFrame(false);
        return;
    }
    if (tickCount % DASH_SHIFT_LIGHT_HALF_PERIOD_TICKS == 0)
    {
        setShiftFrame(!shiftFrameOn);
    }
}

void RidePage::setShiftFrame(bool on)
{
    if (on == shiftFrameOn)
    {
        return;
    }
    shiftFrameOn = on;
    for (int i = 0; i < 4; i++)
    {
        shiftFrame[i].invalidate();  // while visible, so hiding also clears it
        shiftFrame[i].setVisible(on);
        shiftFrame[i].invalidate();
    }
}
