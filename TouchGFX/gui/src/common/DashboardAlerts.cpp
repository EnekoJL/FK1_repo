#include <gui/common/DashboardAlerts.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <stdio.h>
#include <string.h>

namespace DashboardAlerts
{
namespace
{
/* Adds one active alert: the first one (highest priority) keeps its text. */
void raise(Alert_t& alert, AlertId id, const char* text)
{
    if (alert.id == ALERT_NONE)
    {
        alert.id = id;
        snprintf(alert.text, sizeof(alert.text), "%s", text);
    }
    else if (alert.extraCount < 9u)
    {
        alert.extraCount++;
    }
}

bool isRedTemp(bool fresh, int32_t temp_cC, uint32_t (*rgbFor)(int32_t))
{
    return fresh && DashboardFormat::isTempValid(temp_cC) && rgbFor(temp_cC) == DashboardStyle::RGB_DANGER;
}

void raiseTemp(Alert_t& alert, AlertId id, const char* name, int32_t temp_cC)
{
    char text[ALERT_TEXT_SIZE];
    snprintf(text, sizeof(text), "%s %ld °C", name, (long)DashboardFormat::scaled(temp_cC, 100, 0));
    raise(alert, id, text);
}
} // namespace

Alert_t evaluate(const DashboardData_t& data)
{
    Alert_t alert;
    memset(&alert, 0, sizeof(alert));

    const bool bmsFresh = data.fresh.b_bms_data_fresh;
    const uint32_t faults = bmsFresh ? data.bms.ui32_fault_flags : 0u;
    // BMS_OK is checked even with stale BMS data: a dead isoSPI link opens it.
    if (!data.system.b_bms_safety_ok || (faults & DASHBOARD_BMS_FAULT_SAFETY_OPEN) != 0u)
    {
        raise(alert, ALERT_BMS_OK_OPEN, "BMS OK OPEN");
    }
    if ((faults & DASHBOARD_BMS_FAULT_CELL_VOLTAGE) != 0u)
    {
        raise(alert, ALERT_CELL_VOLTAGE, "CELL VOLTAGE FAULT");
    }
    if ((faults & DASHBOARD_BMS_FAULT_CELL_TEMP) != 0u)
    {
        raise(alert, ALERT_BMS_TEMP, "BMS TEMP FAULT");
    }

    const int32_t battery_cC = data.thermal.i16_max_cell_temp_cC;
    if (isRedTemp(bmsFresh, battery_cC, DashboardFormat::rgbForCellTemp))
    {
        raiseTemp(alert, ALERT_BATTERY_HOT, "BATTERY HOT", battery_cC);
    }
    const bool powertrainFresh = data.fresh.b_powertrain_data_fresh;
    const int32_t motor_cC = data.powertrain.i32_motor_temp_cC;
    if (isRedTemp(powertrainFresh, motor_cC, DashboardFormat::rgbForMotorTemp))
    {
        raiseTemp(alert, ALERT_MOTOR_HOT, "MOTOR HOT", motor_cC);
    }
    const int32_t heatsink_cC = data.powertrain.i32_heatsink_temp_cC;
    if (isRedTemp(powertrainFresh, heatsink_cC, DashboardFormat::rgbForHeatsinkTemp))
    {
        raiseTemp(alert, ALERT_INVERTER_HOT, "INVERTER HOT", heatsink_cC);
    }

    const int32_t battery12v_mV = (int32_t)data.sensors.ui32_battery_12v_mV;
    if (data.fresh.b_vehicle_data_fresh && DashboardFormat::rgbFor12v(battery12v_mV) == DashboardStyle::RGB_DANGER)
    {
        char text[ALERT_TEXT_SIZE];
        char volts[12];
        DashboardFormat::fixedPoint(volts, sizeof(volts), battery12v_mV, 1000, 1, " V");
        snprintf(text, sizeof(text), "12 V LOW %s", volts);
        raise(alert, ALERT_12V_LOW, text);
    }

    if (alert.extraCount > 0u)
    {
        const size_t len = strlen(alert.text);
        snprintf(alert.text + len, sizeof(alert.text) - len, " +%u", (unsigned)alert.extraCount);
    }
    return alert;
}
} // namespace DashboardAlerts
