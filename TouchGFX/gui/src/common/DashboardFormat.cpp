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

bool isLeapYear(uint16_t year)
{
    return ((year % 4u) == 0u && (year % 100u) != 0u) || (year % 400u) == 0u;
}

uint8_t daysInMonth(uint16_t year, uint8_t month)
{
    static const uint8_t DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1u || month > 12u)
    {
        return 31u;
    }
    return (month == 2u && isLeapYear(year)) ? 29u : DAYS[month - 1u];
}

void nextDay(DateTime_t& dt)
{
    if (dt.day < daysInMonth(dt.year, dt.month))
    {
        dt.day++;
        return;
    }
    dt.day = 1u;
    if (dt.month < 12u)
    {
        dt.month++;
        return;
    }
    dt.month = 1u;
    dt.year++;
}

void previousDay(DateTime_t& dt)
{
    if (dt.day > 1u)
    {
        dt.day--;
        return;
    }
    if (dt.month > 1u)
    {
        dt.month--;
    }
    else
    {
        dt.month = 12u;
        dt.year--;
    }
    dt.day = daysInMonth(dt.year, dt.month);
}
} // namespace

DateTime_t shiftHours(const DateTime_t& dateTime, int8_t hours)
{
    DateTime_t out = dateTime;
    int32_t hour = (int32_t)dateTime.hour + hours;
    while (hour >= 24)
    {
        hour -= 24;
        nextDay(out);
    }
    while (hour < 0)
    {
        hour += 24;
        previousDay(out);
    }
    out.hour = (uint8_t)hour;
    return out;
}

void duration(char* out, uint16_t size, uint32_t seconds, bool estimated)
{
    const char* prefix = estimated ? "~" : "";
    const unsigned long h = (unsigned long)(seconds / 3600u);
    const unsigned long m = (unsigned long)((seconds / 60u) % 60u);
    const unsigned long s = (unsigned long)(seconds % 60u);
    if (h > 0u)
    {
        snprintf(out, size, "%s%lu:%02lu:%02lu", prefix, h, m, s);
    }
    else
    {
        snprintf(out, size, "%s%lu:%02lu", prefix, m, s);
    }
}

void fileSize(char* out, uint16_t size, uint32_t bytes)
{
    const uint32_t MB = 1024u * 1024u;
    if (bytes < MB)
    {
        snprintf(out, size, "%lu KB", (unsigned long)((bytes + 1023u) / 1024u));
        return;
    }
    const uint32_t tenths = (uint32_t)(((uint64_t)bytes * 10u + MB / 2u) / MB);
    snprintf(out, size, "%lu.%lu MB", (unsigned long)(tenths / 10u), (unsigned long)(tenths % 10u));
}

int32_t textKey(const char* utf8)
{
    uint32_t hash = 2166136261u;
    for (const char* p = utf8; *p != '\0'; p++)
    {
        hash ^= (uint8_t)*p;
        hash *= 16777619u;
    }
    return (int32_t)(hash & 0x7FFFFFFFu);
}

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
    const int32_t temp_C = scaled(temp_cC, 100, 0);
    if (temp_C > DASH_MOTOR_TEMP_RED_ABOVE_C)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_C >= DASH_MOTOR_TEMP_WARN_FROM_C)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}

uint32_t rgbForHeatsinkTemp(int32_t temp_cC)
{
    const int32_t temp_C = scaled(temp_cC, 100, 0);
    if (temp_C >= DASH_HEATSINK_TEMP_RED_FROM_C)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_C > DASH_HEATSINK_TEMP_WARN_ABOVE_C)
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
    const int32_t temp_C = scaled(temp_cC, 100, 0);
    if (temp_C >= DASH_BATT_TEMP_RED_FROM_C)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (temp_C > DASH_BATT_TEMP_WARN_ABOVE_C)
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

uint32_t rgbFor12v(int32_t battery_12v_mV)
{
    if (battery_12v_mV < DASH_12V_LOW_mV)
    {
        return DashboardStyle::RGB_DANGER;
    }
    if (battery_12v_mV <= DASH_12V_WARN_mV)
    {
        return DashboardStyle::RGB_WARNING;
    }
    return DashboardStyle::RGB_TEXT;
}
uint32_t rgbForCellBar(int32_t cell_mV, bool isHighest, bool isLowest)
{
    const uint32_t threshold = rgbForCellVoltage(cell_mV);
    if (threshold != DashboardStyle::RGB_ACCENT || isHighest == isLowest)
    {
        return threshold;
    }
    return isHighest ? DashboardStyle::RGB_MARK_HIGH : DashboardStyle::RGB_MARK_LOW;
}

TempExtremes_t tempExtremes(const int16_t* temps_cC, uint8_t count)
{
    TempExtremes_t result = {0, 0, 0, 0};
    for (uint8_t i = 0; i < count; i++)
    {
        if (!isTempValid(temps_cC[i]))
        {
            continue;
        }
        if (result.validCount == 0 || temps_cC[i] > temps_cC[result.hottest])
        {
            result.hottest = i;
        }
        if (result.validCount == 0 || temps_cC[i] < temps_cC[result.coldest])
        {
            result.coldest = i;
        }
        result.validCount++;
    }
    if (result.validCount >= 2)
    {
        result.spread_cC = temps_cC[result.hottest] - temps_cC[result.coldest];
    }
    return result;
}
} // namespace DashboardFormat
