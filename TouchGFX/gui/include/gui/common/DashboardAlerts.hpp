/**
 * @file    DashboardAlerts.hpp
 * @brief   Rider alerts for the header banner (user, 2026-12-06). Pure: no
 *          widgets, host-testable (TouchGFX/tools/gui_host_tests.sh).
 *
 *          Sources, most important first (only that one is shown, "+N" says
 *          how many more are active):
 *            BMS_OK (PG10) open, BMS cell voltage fault, BMS temperature fault,
 *            battery / motor / inverter temperature in red, 12 V in red.
 *          The red limits are the ones of the value colours (rgbFor* in
 *          DashboardFormat, DashboardLimits.hpp): alert <=> that value is red.
 *          Amber values and stale data ("---") raise no alert.
 *          Display only: nothing here commands the vehicle (B.10.2.1).
 */
#ifndef DASHBOARDALERTS_HPP
#define DASHBOARDALERTS_HPP

#include <stdint.h>
#include <gui/model/DashboardData.hpp>

namespace DashboardAlerts
{
enum AlertId
{
    ALERT_NONE = 0,
    ALERT_BMS_OK_OPEN,
    ALERT_CELL_VOLTAGE,
    ALERT_BMS_TEMP,
    ALERT_BATTERY_HOT,
    ALERT_MOTOR_HOT,
    ALERT_INVERTER_HOT,
    ALERT_12V_LOW
};

static const uint16_t ALERT_TEXT_SIZE = 24;   /* = ValueText buffer */

typedef struct
{
    AlertId id;                   /* ALERT_NONE = nothing to show            */
    uint8_t extraCount;           /* other active alerts (shown as "+N")    */
    char text[ALERT_TEXT_SIZE];   /* UTF-8, glyphs of the Value typography  */
} Alert_t;

/** The alert to show for this snapshot. */
Alert_t evaluate(const DashboardData_t& data);
} // namespace DashboardAlerts

#endif // DASHBOARDALERTS_HPP
