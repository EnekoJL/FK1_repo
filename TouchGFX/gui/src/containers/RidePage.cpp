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
const int16_t GAUGE_CENTER_X = SCREEN_WIDTH / 2;
const int16_t GAUGE_CENTER_Y = 222;
const int16_t RIGHT_COLUMN_X = 630;
const int16_t TORQUE_BAR_X = 100;
const int16_t TORQUE_BAR_Y = 384;
const int16_t TORQUE_BAR_WIDTH = 520;
const int16_t TORQUE_BAR_HEIGHT = 20;
const int16_t THROTTLE_REGEN_PIXELS = 100;  // throttle bar: 100 px regen, 200 px drive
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
    rpmText.setup(TypedText(T_WC_RPM), 290, 140, 220, 116, RGB_TEXT);
    add(rpmText);
    setupLabel(rpmUnit, T_UNIT_RPM, 350, 252, 100, RGB_LABEL);
    speedText.setup(TypedText(T_WC_SPEED), 310, 272, 180, 72, RGB_TEXT);
    add(speedText);
    setupLabel(speedUnit, T_UNIT_KMH, 350, 340, 100, RGB_LABEL);

    setupLabel(throttleLabel, T_LBL_THROTTLE, MARGIN, 8, 150, RGB_LABEL);
    throttleBar.setup(28, 40, 44, 300, Bar::VERTICAL,
                      DASH_THROTTLE_MIN_percent_x10, DASH_THROTTLE_MAX_percent_x10, THROTTLE_REGEN_PIXELS);
    add(throttleBar);
    throttleText.setup(TypedText(T_WC_VALUE_L), 84, 150, 100, 42, RGB_TEXT);
    add(throttleText);
    setupLabel(regenLabel, T_LBL_REGEN, 84, 304, 90, RGB_REGEN);

    setupLabel(batteryTempLabel, T_LBL_BATT_TEMP, RIGHT_COLUMN_X, 8, 154, RGB_LABEL);
    batteryTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 32, 154, 42, RGB_TEXT);
    add(batteryTempText);
    setupLabel(motorTempLabel, T_LBL_MOTOR_TEMP, RIGHT_COLUMN_X, 100, 154, RGB_LABEL);
    motorTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 124, 154, 42, RGB_TEXT);
    add(motorTempText);
    setupLabel(heatsinkTempLabel, T_LBL_INV_TEMP, RIGHT_COLUMN_X, 192, 154, RGB_LABEL);
    heatsinkTempText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 216, 154, 42, RGB_TEXT);
    add(heatsinkTempText);
    setupLabel(battery12vLabel, T_LBL_12V, RIGHT_COLUMN_X, 284, 154, RGB_LABEL);
    battery12vText.setup(TypedText(T_WC_VALUE_L), RIGHT_COLUMN_X, 308, 154, 42, RGB_TEXT);
    add(battery12vText);

    setupLabel(torqueLabel, T_LBL_TORQUE, MARGIN, 382, 80, RGB_LABEL);
    torqueBar.setup(TORQUE_BAR_X, TORQUE_BAR_Y, TORQUE_BAR_WIDTH, TORQUE_BAR_HEIGHT, Bar::HORIZONTAL,
                    DASH_TORQUE_SCALE_MIN_mNm, DASH_TORQUE_SCALE_MAX_mNm,
                    (int16_t)((int32_t)TORQUE_BAR_WIDTH * -DASH_TORQUE_SCALE_MIN_mNm
                              / (DASH_TORQUE_SCALE_MAX_mNm - DASH_TORQUE_SCALE_MIN_mNm)));
    add(torqueBar);
    torqueDemandMarker.setPosition(TORQUE_BAR_X, TORQUE_BAR_Y - 6, 4, TORQUE_BAR_HEIGHT + 12);
    torqueDemandMarker.setColor(color(RGB_TEXT));
    torqueDemandMarker.setVisible(false);
    add(torqueDemandMarker);
    torqueText.setup(TypedText(T_WC_SMALL_L), 632, 376, 160, 34, RGB_TEXT);
    add(torqueText);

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

    updateTorque(powertrain);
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
    torqueBar.clear();
    if (torqueDemandMarker.isVisible())
    {
        torqueDemandMarker.invalidate();
        torqueDemandMarker.setVisible(false);
    }
    torqueText.showDashes();
    torqueText.setRgb(RGB_STALE);
    motorTempText.showDashes();
    motorTempText.setRgb(RGB_STALE);
    heatsinkTempText.showDashes();
    heatsinkTempText.setRgb(RGB_STALE);
    setShiftFrame(false);
}

void RidePage::updateTorque(const DashboardPowertrain_t& powertrain)
{
    torqueBar.setValue(powertrain.i32_actual_torque_mNm, RGB_ACCENT, RGB_REGEN);

    const int16_t markerX = TORQUE_BAR_X + torqueBar.pixelFor(powertrain.i32_torque_demand_mNm) - 2;
    if (markerX != torqueDemandMarker.getX() || !torqueDemandMarker.isVisible())
    {
        torqueDemandMarker.invalidate();
        torqueDemandMarker.setX(markerX);
        torqueDemandMarker.setVisible(true);
        torqueDemandMarker.invalidate();
    }

    // Text "actual / demand Nm", whole newton-metres
    const int32_t actual_Nm = powertrain.i32_actual_torque_mNm / 1000;
    const int32_t demand_Nm = powertrain.i32_torque_demand_mNm / 1000;
    const int32_t key = actual_Nm * 1000 + demand_Nm;
    if (!torqueText.isShowing(key))
    {
        char text[24];
        snprintf(text, sizeof(text), "%ld / %ld Nm", (long)actual_Nm, (long)demand_Nm);
        torqueText.showText(key, text);
    }
    torqueText.setRgb(RGB_TEXT);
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
