#include <gui/containers/BatteryPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
/* Row 1: pack figures (labels y 6, values y 28) */
const int16_t COLUMN_WIDTH = 200;
/* Row 2: cell statistics (labels y 78, values y 100) */
/* Row 3: cell bars */
const int16_t CELL_BAR_X = 22;
const int16_t CELL_BAR_Y = 166;
const int16_t CELL_BAR_STEP = 27;
const int16_t CELL_BAR_WIDTH = 22;
const int16_t CELL_BAR_HEIGHT = 116;
const int32_t CELL_BAR_MIN_STUB_mV = 60;  // a cell at or below the floor still shows a stub
/* Row 4: pack NTC tiles */
const int16_t NTC_TILE_X = 20;
const int16_t NTC_TILE_Y = 314;
const int16_t NTC_TILE_STEP = 152;
const int16_t NTC_TILE_WIDTH = 140;
const int16_t NTC_TILE_HEIGHT = 38;
/* Row 5: thermal and BMS health (labels y 358, values y 380) */
const int16_t ROW5_LABEL_Y = 358;
const int16_t ROW5_VALUE_Y = 380;
const int32_t SAFETY_OK_KEY = 1;
const int32_t SAFETY_TRIP_KEY = 0;

void showTemp(ValueText& text, int32_t temp_cC)
{
    if (!DashboardFormat::isTempValid(temp_cC))
    {
        text.showDashes();
        text.setRgb(RGB_STALE);
        return;
    }
    text.showNumber(temp_cC, 100, 0, " °C");
    text.setRgb(DashboardFormat::rgbForCellTemp(temp_cC));
}

void showDashes(ValueText& text)
{
    text.showDashes();
    text.setRgb(RGB_STALE);
}
} // namespace

BatteryPage::BatteryPage()
    : labelCount(0)
{
}

void BatteryPage::addLabel(TypedTextId textId, int16_t x, int16_t y, int16_t width)
{
    TextArea& label = labels[labelCount++];
    label.setTypedText(TypedText(textId));
    label.setPosition(x, y, width, 26);
    label.setColor(color(RGB_LABEL));
    add(label);
}

void BatteryPage::setup()
{
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);

    addLabel(T_LBL_PACK, MARGIN, 6, COLUMN_WIDTH);
    addLabel(T_LBL_CURRENT, MARGIN + COLUMN_WIDTH, 6, COLUMN_WIDTH);
    addLabel(T_LBL_POWER, MARGIN + 2 * COLUMN_WIDTH, 6, COLUMN_WIDTH);
    addLabel(T_LBL_SOC, MARGIN + 3 * COLUMN_WIDTH, 6, COLUMN_WIDTH);
    packVoltageText.setup(TypedText(T_WC_VALUE_L), MARGIN, 28, COLUMN_WIDTH - 10, 42, RGB_TEXT);
    currentText.setup(TypedText(T_WC_VALUE_L), MARGIN + COLUMN_WIDTH, 28, COLUMN_WIDTH - 10, 42, RGB_TEXT);
    powerText.setup(TypedText(T_WC_VALUE_L), MARGIN + 2 * COLUMN_WIDTH, 28, COLUMN_WIDTH - 10, 42, RGB_TEXT);
    socText.setup(TypedText(T_WC_VALUE_L), MARGIN + 3 * COLUMN_WIDTH, 28, COLUMN_WIDTH - 10, 42, RGB_STALE);
    add(packVoltageText);
    add(currentText);
    add(powerText);
    add(socText);
    socText.showText(0, "--");  // SOC is still a placeholder in the firmware

    addLabel(T_LBL_CELL_MIN, MARGIN, 78, COLUMN_WIDTH);
    addLabel(T_LBL_CELL_MAX, MARGIN + COLUMN_WIDTH, 78, COLUMN_WIDTH);
    addLabel(T_LBL_CELL_AVG, MARGIN + 2 * COLUMN_WIDTH, 78, COLUMN_WIDTH);
    addLabel(T_LBL_CELL_DELTA, MARGIN + 3 * COLUMN_WIDTH, 78, COLUMN_WIDTH);
    cellMinText.setup(TypedText(T_WC_SMALL_L), MARGIN, 100, COLUMN_WIDTH - 10, 34, RGB_TEXT);
    cellMaxText.setup(TypedText(T_WC_SMALL_L), MARGIN + COLUMN_WIDTH, 100, COLUMN_WIDTH - 10, 34, RGB_TEXT);
    cellAvgText.setup(TypedText(T_WC_SMALL_L), MARGIN + 2 * COLUMN_WIDTH, 100, COLUMN_WIDTH - 10, 34, RGB_TEXT);
    cellDeltaText.setup(TypedText(T_WC_SMALL_L), MARGIN + 3 * COLUMN_WIDTH, 100, COLUMN_WIDTH - 10, 34, RGB_TEXT);
    add(cellMinText);
    add(cellMaxText);
    add(cellAvgText);
    add(cellDeltaText);

    addLabel(T_LBL_CELLS, CELL_BAR_X, 138, 400);
    setupCells();
    addLabel(T_LBL_PACK_NTC, NTC_TILE_X, 288, 300);
    setupNtcs();

    addLabel(T_LBL_SAFETY, MARGIN, ROW5_LABEL_Y, 150);
    addLabel(T_LBL_TEMP_MAX, 176, ROW5_LABEL_Y, 150);
    addLabel(T_LBL_TEMP_MIN, 336, ROW5_LABEL_Y, 100);
    addLabel(T_LBL_TEMP_AVG, 446, ROW5_LABEL_Y, 100);
    addLabel(T_LBL_FAULTS, 556, ROW5_LABEL_Y, 120);
    addLabel(T_LBL_PEC, 686, ROW5_LABEL_Y, 98);
    safetyText.setup(TypedText(T_WC_SMALL_L), MARGIN, ROW5_VALUE_Y, 150, 34, RGB_DANGER);
    tempMaxText.setup(TypedText(T_WC_SMALL_L), 176, ROW5_VALUE_Y, 154, 34, RGB_TEXT);
    tempMinText.setup(TypedText(T_WC_SMALL_L), 336, ROW5_VALUE_Y, 104, 34, RGB_TEXT);
    tempAvgText.setup(TypedText(T_WC_SMALL_L), 446, ROW5_VALUE_Y, 104, 34, RGB_TEXT);
    faultsText.setup(TypedText(T_WC_SMALL_L), 556, ROW5_VALUE_Y, 124, 34, RGB_TEXT);
    pecText.setup(TypedText(T_WC_SMALL_L), 686, ROW5_VALUE_Y, 98, 34, RGB_TEXT);
    add(safetyText);
    add(tempMaxText);
    add(tempMinText);
    add(tempAvgText);
    add(faultsText);
    add(pecText);

    showBmsStale();
    showDashes(currentText);
    showDashes(powerText);
}

void BatteryPage::setupCells()
{
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        cellBars[i].setup(CELL_BAR_X + i * CELL_BAR_STEP, CELL_BAR_Y, CELL_BAR_WIDTH, CELL_BAR_HEIGHT, Bar::VERTICAL,
                          0, DASH_CELL_ABS_MAX_mV - DASH_CELL_END_OF_DISCHARGE_mV, 0);
        add(cellBars[i]);
    }
}

void BatteryPage::setupNtcs()
{
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        const int16_t x = NTC_TILE_X + i * NTC_TILE_STEP;
        ntcTiles[i].setPosition(x, NTC_TILE_Y, NTC_TILE_WIDTH, NTC_TILE_HEIGHT);
        ntcTiles[i].setColor(color(RGB_PANEL));
        add(ntcTiles[i]);
        ntcTexts[i].setup(TypedText(T_WC_SMALL_C), x, NTC_TILE_Y + 2, NTC_TILE_WIDTH, NTC_TILE_HEIGHT - 2, RGB_TEXT);
        add(ntcTexts[i]);
    }
}

void BatteryPage::update(const DashboardData_t& data)
{
    updatePack(data);
    updateSafety(data.system);  // always current, also with stale BMS data
    if (!data.fresh.b_bms_data_fresh)
    {
        showBmsStale();
        return;
    }
    updateCellStats(data.bms);
    updateCellBars(data.bms);
    updateNtcs(data.bms);
    updateThermal(data);
    updateFaults(data.bms);
}

void BatteryPage::updatePack(const DashboardData_t& data)
{
    if (data.fresh.b_bms_data_fresh)
    {
        const int32_t pack_mV = (int32_t)data.bms.ui32_pack_voltage_mV;
        packVoltageText.showNumber(pack_mV, 1000, 2, " V");
        packVoltageText.setRgb(DashboardFormat::rgbForPackVoltage(pack_mV));
    }
    else
    {
        showDashes(packVoltageText);
    }

    // Battery current as the Sevcon measures it (no IVT-S on this bike)
    if (data.fresh.b_powertrain_data_fresh)
    {
        currentText.showNumber(data.powertrain.i32_inverter_battery_current_mA, 1000, 1, " A");
        currentText.setRgb(RGB_TEXT);
    }
    else
    {
        showDashes(currentText);
    }

    int32_t power_W = 0;
    if (DashboardFormat::computePackPower_W(data, power_W))
    {
        powerText.showNumber(power_W, 1000, 1, " kW");
        powerText.setRgb(RGB_TEXT);
    }
    else
    {
        showDashes(powerText);
    }
}

void BatteryPage::updateCellStats(const DashboardBms_t& bms)
{
    const DashboardCellStats_t& stats = bms.cell_stats;
    char text[24];

    const int32_t minKey = stats.ui16_min_mV * 100 + stats.ui8_min_cell_id;
    if (!cellMinText.isShowing(minKey))
    {
        snprintf(text, sizeof(text), "%u.%03u V #%u", stats.ui16_min_mV / 1000u, stats.ui16_min_mV % 1000u,
                 stats.ui8_min_cell_id + 1u);
        cellMinText.showText(minKey, text);
    }
    cellMinText.setRgb(DashboardFormat::rgbForCellVoltage(stats.ui16_min_mV));

    const int32_t maxKey = stats.ui16_max_mV * 100 + stats.ui8_max_cell_id;
    if (!cellMaxText.isShowing(maxKey))
    {
        snprintf(text, sizeof(text), "%u.%03u V #%u", stats.ui16_max_mV / 1000u, stats.ui16_max_mV % 1000u,
                 stats.ui8_max_cell_id + 1u);
        cellMaxText.showText(maxKey, text);
    }
    cellMaxText.setRgb(DashboardFormat::rgbForCellVoltage(stats.ui16_max_mV));

    cellAvgText.showNumber(stats.ui16_mean_mV, 1000, 3, " V");
    cellAvgText.setRgb(RGB_TEXT);
    cellDeltaText.showNumber(stats.ui16_max_mV - stats.ui16_min_mV, 1, 0, " mV");
    cellDeltaText.setRgb(RGB_TEXT);
}

void BatteryPage::updateCellBars(const DashboardBms_t& bms)
{
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        const int32_t cell_mV = bms.ui16_cell_mV[i];
        int32_t height_mV = cell_mV - DASH_CELL_END_OF_DISCHARGE_mV;
        if (height_mV < CELL_BAR_MIN_STUB_mV)
        {
            height_mV = CELL_BAR_MIN_STUB_mV;
        }
        const uint32_t rgb = DashboardFormat::rgbForCellVoltage(cell_mV);
        cellBars[i].setValue(height_mV, rgb, rgb);
    }
}

void BatteryPage::updateNtcs(const DashboardBms_t& bms)
{
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        const int32_t temp_cC = bms.i16_pack_ntc_cC[i];
        if (DashboardFormat::isTempValid(temp_cC))
        {
            ntcTexts[i].showNumber(temp_cC, 100, 0, "");
            ntcTexts[i].setRgb(DashboardFormat::rgbForCellTemp(temp_cC));
        }
        else
        {
            showDashes(ntcTexts[i]);
        }
    }
}

void BatteryPage::updateThermal(const DashboardData_t& data)
{
    const DashboardThermal_t& thermal = data.thermal;
    if (DashboardFormat::isTempValid(thermal.i16_max_cell_temp_cC))
    {
        const int32_t maxKey = thermal.i16_max_cell_temp_cC * 100 + thermal.ui8_hottest_cell_id;
        if (!tempMaxText.isShowing(maxKey))
        {
            char text[24];
            snprintf(text, sizeof(text), "%d °C #%u", (thermal.i16_max_cell_temp_cC + 50) / 100,
                     thermal.ui8_hottest_cell_id + 1u);
            tempMaxText.showText(maxKey, text);
        }
        tempMaxText.setRgb(DashboardFormat::rgbForCellTemp(thermal.i16_max_cell_temp_cC));
    }
    else
    {
        showDashes(tempMaxText);
    }
    showTemp(tempMinText, thermal.i16_min_cell_temp_cC);
    showTemp(tempAvgText, thermal.i16_avg_cell_temp_cC);
}

void BatteryPage::updateFaults(const DashboardBms_t& bms)
{
    const int32_t flags = (int32_t)bms.ui32_fault_flags;
    if (!faultsText.isShowing(flags))
    {
        char text[16];
        snprintf(text, sizeof(text), "0x%lX", (unsigned long)bms.ui32_fault_flags);
        faultsText.showText(flags, text);
    }
    faultsText.setRgb(flags != 0 ? RGB_DANGER : RGB_TEXT);

    pecText.showNumber(bms.ui16_pec_errors, 1, 0, "");
    pecText.setRgb(bms.ui16_pec_errors != 0 ? RGB_WARNING : RGB_TEXT);
}

void BatteryPage::updateSafety(const DashboardSystem_t& system)
{
    // BMS_OK (PG10): HIGH = OK; LOW = safety loop open (fault, no BMS link, or boot)
    if (system.b_bms_safety_ok)
    {
        if (!safetyText.isShowing(SAFETY_OK_KEY))
        {
            safetyText.showText(SAFETY_OK_KEY, "OK");
        }
        safetyText.setRgb(RGB_OK);
    }
    else
    {
        if (!safetyText.isShowing(SAFETY_TRIP_KEY))
        {
            safetyText.showText(SAFETY_TRIP_KEY, "OPEN");
        }
        safetyText.setRgb(RGB_DANGER);
    }
}

void BatteryPage::showBmsStale()
{
    showDashes(cellMinText);
    showDashes(cellMaxText);
    showDashes(cellAvgText);
    showDashes(cellDeltaText);
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        cellBars[i].clear();
    }
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        showDashes(ntcTexts[i]);
    }
    showDashes(tempMaxText);
    showDashes(tempMinText);
    showDashes(tempAvgText);
    showDashes(faultsText);
    showDashes(pecText);
}
