/**
 * @file    BatteryPage.hpp
 * @brief   Battery page: pack voltage / current / power / SOC, cell min / max /
 *          mean / delta, 28 cell bars, 5 pack NTC tiles (2025 BMS board),
 *          BMS_OK safety output (PG10), thermal stats, BMS faults and PEC errors.
 */
#ifndef BATTERYPAGE_HPP
#define BATTERYPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/Bar.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class BatteryPage : public touchgfx::Container
{
public:
    BatteryPage();

    void setup();
    void update(const DashboardData_t& data);

private:
    static const int LABEL_COUNT = 16;

    touchgfx::TextArea labels[LABEL_COUNT];
    int labelCount;

    ValueText packVoltageText;
    ValueText currentText;
    ValueText powerText;
    ValueText socText;

    ValueText cellMinText;
    ValueText cellMaxText;
    ValueText cellAvgText;
    ValueText cellDeltaText;

    Bar cellBars[DASHBOARD_CELL_COUNT];
    touchgfx::Box ntcTiles[DASHBOARD_PACK_NTC_COUNT];
    ValueText ntcTexts[DASHBOARD_PACK_NTC_COUNT];

    ValueText safetyText;
    ValueText tempMaxText;
    ValueText tempMinText;
    ValueText tempAvgText;
    ValueText faultsText;
    ValueText pecText;

    void addLabel(touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width);
    void setupCells();
    void setupNtcs();
    void updatePack(const DashboardData_t& data);
    void updateCellStats(const DashboardBms_t& bms);
    void updateCellBars(const DashboardBms_t& bms);
    void updateNtcs(const DashboardBms_t& bms);
    void updateThermal(const DashboardData_t& data);
    void updateFaults(const DashboardBms_t& bms);
    void updateSafety(const DashboardSystem_t& system);
    void showBmsStale();
};

#endif // BATTERYPAGE_HPP
