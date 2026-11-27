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
 * Pack power = BMS pack voltage x IVT-S current, in W (sign as the IVT-S
 * sends the current). Returns false when either input is stale or invalid.
 */
bool computePackPower_W(const DashboardData_t& data, int32_t& power_W);

/**
 * GPS coordinate in micro-degrees -> "41.472345° N" (latitude) or
 * "4.991234° W" (longitude): 6 decimals, hemisphere letter instead of a sign.
 */
void coordinate(char* out, uint16_t size, int32_t value_udeg, bool isLatitude);

/* Colour (0xRRGGBB) for a value, by the thresholds in DashboardLimits.hpp */
uint32_t rgbForRpm(int32_t rpm);
uint32_t rgbForMotorTemp(int32_t temp_cC);
uint32_t rgbForCellVoltage(int32_t cell_mV);
uint32_t rgbForCellTemp(int32_t temp_cC);
uint32_t rgbForPackVoltage(int32_t pack_mV);
} // namespace DashboardFormat

#endif // DASHBOARDFORMAT_HPP
