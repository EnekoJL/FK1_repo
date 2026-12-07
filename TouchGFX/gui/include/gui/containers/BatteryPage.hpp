/**
 * @file    BatteryPage.hpp
 * @brief   Battery page (layout of 2026-12-07): pack voltage, cell mean / max /
 *          min (with cell number) / spread, 28 cell bars on a 2.6-4.25 V axis
 *          with the cell number under each bar (highest light blue, lowest
 *          deep blue), 5 pack NTC tiles (2025 BMS board; hottest framed red,
 *          coldest blue) + their spread ΔT, BMS_OK safety output (PG10).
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
    static const int LABEL_COUNT = 7;

    touchgfx::TextArea labels[LABEL_COUNT];
    int labelCount;

    ValueText packVoltageText;
    ValueText cellAvgText;
    ValueText cellMaxLabel;   /* "CELL MAX  #n", in the colour of that cell's bar */
    ValueText cellMaxText;
    ValueText cellMinLabel;
    ValueText cellMinText;
    ValueText cellDeltaText;

    Bar cellBars[DASHBOARD_CELL_COUNT];
    static const int AXIS_TICK_COUNT = 5;
    ValueText axisVoltages[AXIS_TICK_COUNT];          /* y axis: 4.25 ... 2.6 V */
    touchgfx::Box axisGridLines[AXIS_TICK_COUNT - 2]; /* across the bars at the inner ticks */
    ValueText cellNumbers[DASHBOARD_CELL_COUNT];      /* x axis: 1 ... 28 */

    touchgfx::Box ntcFrames[DASHBOARD_PACK_NTC_COUNT];   /* red = hottest, blue = coldest */
    touchgfx::Box ntcTiles[DASHBOARD_PACK_NTC_COUNT];
    ValueText ntcTexts[DASHBOARD_PACK_NTC_COUNT];
    uint32_t ntcFrameRgb[DASHBOARD_PACK_NTC_COUNT];
    touchgfx::Box deltaTTile;
    ValueText deltaTText;

    ValueText safetyText;

    void addLabel(touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width);
    void setupStats();
    void setupCells();
    void setupCellAxes();
    void setupNtcs();
    void updatePack(const DashboardData_t& data);
    void updateCellStats(const DashboardBms_t& bms);
    void updateCellBars(const DashboardBms_t& bms);
    void updateNtcs(const DashboardBms_t& bms);
    void setNtcFrame(uint32_t index, uint32_t rgb);
    void updateSafety(const DashboardSystem_t& system);
    void showBmsStale();
};

#endif // BATTERYPAGE_HPP
