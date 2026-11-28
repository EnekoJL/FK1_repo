#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/model/DashboardData.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <stdio.h>

namespace DashboardFormat
{
namespace
{
int32_t powerOfTen(uint8_t exponent)
{
    int32_t result = 1;
    for (uint8_t i = 0; i < exponent; i++)
    {
        result *= 10;
    }
    return result;
}
} // namespace

int32_t scaled(int32_t value, int32_t divisor, uint8_t decimals)
{
    const int64_t numerator = (int64_t)value * powerOfTen(decimals);
    const int64_t half = divisor / 2;
    return (int32_t)((numerator >= 0) ? (numerator + half) / divisor : (numerator - half) / divisor);
}

void fixedPoint(char* out, uint16_t size, int32_t value, int32_t divisor, uint8_t decimals, const char* unit)
{
    const int32_t scale = powerOfTen(decimals);
    const int32_t shown = scaled(value, divisor, decimals);

    const char* sign = (shown < 0) ? "-" : "";
    const uint32_t magnitude = (uint32_t)((shown < 0) ? -shown : shown);
    const unsigned long whole = (unsigned long)(magnitude / (uint32_t)scale);
    const unsigned long fraction = (unsigned long)(magnitude % (uint32_t)scale);

    if (decimals == 0)
    {
        snprintf(out, size, "%s%lu%s", sign, whole, unit);
    }
    else
    {
        snprintf(out, size, "%s%lu.%0*lu%s", sign, whole, (int)decimals, fraction, unit);
    }
}

void coordinate(char* out, uint16_t size, int32_t value_udeg, bool isLatitude)
{
    const bool negative = value_udeg < 0;
    const uint32_t magnitude = (uint32_t)(negative ? -(int64_t)value_udeg : (int64_t)value_udeg);
    const char hemisphere = isLatitude ? (negative ? 'S' : 'N') : (negative ? 'W' : 'E');
    snprintf(out, size, "%lu.%06lu\xC2\xB0 %c", (unsigned long)(magnitude / 1000000u),
             (unsigned long)(magnitude % 1000000u), hemisphere);
}

bool isTempValid(int32_t temp_cC)
{
    return temp_cC != DASHBOARD_TEMP_ERROR_cC;
}

bool computePackPower_W(const DashboardData_t& data, int32_t& power_W)
{
    if (!data.fresh.b_powertrain_data_fresh)
    {
        return false;
    }
    // mV x mA = uW; / 1 000 000 = W
    power_W = (int32_t)((int64_t)data.powertrain.ui32_battery_voltage_mV
                        * data.powertrain.i32_inverter_battery_current_mA / 1000000);
    return true;
}

uint32_t rgbForRpm(int32_t rpm)
{
    if (rpm >= DASH_RPM_MAX_rpm)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (rpm >= DASH_RPM_NOMINAL_rpm)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_ACCENT;
}

uint32_t rgbForMotorTemp(int32_t temp_cC)
{
    if (temp_cC >= DASH_MOTOR_TEMP_MAX_cC)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_cC >= DASH_MOTOR_TEMP_WARN_cC)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}

uint32_t rgbForHeatsinkTemp(int32_t temp_cC)
{
    if (temp_cC >= DASH_HEATSINK_TEMP_MAX_cC)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_cC >= DASH_HEATSINK_TEMP_WARN_cC)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}

uint32_t rgbForCellVoltage(int32_t cell_mV)
{
    if (cell_mV <= DASH_CELL_END_OF_DISCHARGE_mV || cell_mV >= DASH_CELL_ABS_MAX_mV)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (cell_mV < DASH_CELL_LOW_WARN_mV || cell_mV > DASH_CELL_CHARGE_LIMIT_mV)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_ACCENT;
}

uint32_t rgbForCellTemp(int32_t temp_cC)
{
    if (temp_cC >= DASH_CELL_DISCHARGE_MAX_TEMP_cC)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_cC >= DASH_CELL_CHARGE_MAX_TEMP_cC)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}

uint32_t rgbForPackVoltage(int32_t pack_mV)
{
    if (pack_mV <= DASH_PACK_MIN_mV || pack_mV >= DASH_PACK_REGULATION_MAX_mV)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (pack_mV > DASH_PACK_FULL_mV)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}
} // namespace DashboardFormat
