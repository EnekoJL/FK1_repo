/**
 * @file    DashboardFormat.hpp
 * @brief   Presentation rules with no TouchGFX widgets: fixed-point -> text,
 *          sentinel checks and value -> colour by threshold (DashboardLimits.hpp).
 */
#ifndef DASHBOARDFORMAT_HPP
#define DASHBOARDFORMAT_HPP

#include <stdint.h>
#include <gui/model/DashboardData.hpp>

namespace DashboardFormat
{
/** Text for a value that cannot be trusted (stale domain, sentinel). */
static const char* const DASHES = "---";

/**
 * value / divisor scaled to the shown decimals and rounded half away from
 * zero, e.g. scaled(112437, 1000, 1) = 1124. Two values with the same result
 * show the same text.
 */
int32_t scaled(int32_t value, int32_t divisor, uint8_t decimals);

/**
 * Writes value / divisor with a fixed number of decimals, rounded half away
 * from zero, followed by unit (UTF-8, e.g. " V", " °C").
 * Example: fixedPoint(out, n, 112437, 1000, 1, " V") -> "112.4 V".
 */
void fixedPoint(char* out, uint16_t size, int32_t value, int32_t divisor, uint8_t decimals, const char* unit);

/** True unless the temperature is the open / shorted NTC sentinel. */
bool isTempValid(int32_t temp_cC);

/**
 * Battery power = DC bus voltage x battery current, both from the Sevcon
 * (TPDO3, same frame), in W; discharge > 0 if the Sevcon sends discharge
 * current as positive (sign to confirm on the bike). False when the
 * powertrain data is stale.
 */
bool computePackPower_W(const DashboardData_t& data, int32_t& power_W);

/** Calendar date and time (no time zone of its own). */
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
} DateTime_t;

/** dateTime + hours (-23..23), with the day / month / year rollover
 *  (leap years included). Used for UTC -> local time (DASH_LOCAL_UTC_OFFSET_h). */
DateTime_t shiftHours(const DateTime_t& dateTime, int8_t hours);

/** Duration as "m:ss" (< 1 h) or "h:mm:ss"; prefix "~" when estimated. */
void duration(char* out, uint16_t size, uint32_t seconds, bool estimated);

/** File size: "N KB" below 1 MB, else "N.N MB" (1 KB = 1024 B, as Windows shows it). */
void fileSize(char* out, uint16_t size, uint32_t bytes);

/** Stable key of a text for ValueText (FNV-1a, non-negative). */
int32_t textKey(const char* utf8);

/* Colour (0xRRGGBB) for a value, by the thresholds in DashboardLimits.hpp */
uint32_t rgbForRpm(int32_t rpm);
uint32_t rgbForMotorTemp(int32_t temp_cC);
uint32_t rgbForHeatsinkTemp(int32_t temp_cC);
uint32_t rgbForCellVoltage(int32_t cell_mV);
uint32_t rgbForCellTemp(int32_t temp_cC);
uint32_t rgbForPackVoltage(int32_t pack_mV);
uint32_t rgbFor12v(int32_t battery_12v_mV);

/**
 * Colour of one cell bar on BATTERY: the voltage threshold colour when the
 * cell is out of the normal range (amber / red always win); otherwise
 * RGB_MARK_HIGH for the highest cell, RGB_MARK_LOW for the lowest one,
 * accent for the rest. No mark when max == min (all cells equal).
 */
uint32_t rgbForCellBar(int32_t cell_mV, bool isHighest, bool isLowest);

/** Hottest / coldest of the valid temperatures of a list (first one on ties). */
struct TempExtremes_t
{
    uint8_t validCount;   /* temperatures that passed isTempValid()        */
    uint8_t hottest;      /* index, meaningful when validCount > 0         */
    uint8_t coldest;
    int32_t spread_cC;    /* hottest - coldest, 0 when validCount < 2      */
};
TempExtremes_t tempExtremes(const int16_t* temps_cC, uint8_t count);
} // namespace DashboardFormat

#endif // DASHBOARDFORMAT_HPP
