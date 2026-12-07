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
/* Row 1: pack and cell statistics (labels y 6, values y 28) */
const int16_t STATS_LABEL_Y = 6;
const int16_t STATS_VALUE_Y = 28;
const int16_t STATS_VALUE_HEIGHT = 42;
const int16_t PACK_X = MARGIN;
const int16_t PACK_WIDTH = 170;
const int16_t AVG_X = PACK_X + PACK_WIDTH;
const int16_t MAX_X = AVG_X + 160;
const int16_t MIN_X = MAX_X + 160;
const int16_t DELTA_X = MIN_X + 160;
const int16_t STAT_WIDTH = 150;
/* Row 2: cell bars with a voltage axis on the left and cell numbers below */
const int16_t CELLS_LABEL_Y = 74;
const int16_t CELL_BAR_X = 50;
const int16_t CELL_BAR_Y = 104;
const int16_t CELL_BAR_STEP = 26;
const int16_t CELL_BAR_WIDTH = 20;
const int16_t CELL_BAR_HEIGHT = 166;
const int32_t CELL_AXIS_MIN_mV = 2600;    // bar bottom (user, 2026-12-07)
const int32_t CELL_AXIS_MAX_mV = DASH_CELL_ABS_MAX_mV;  // bar top, 4.25 V
const int32_t CELL_BAR_MIN_STUB_mV = 30;  // a cell at or below the bottom still shows a stub
const int32_t AXIS_TICKS_mV[] = {4250, 4000, 3500, 3000, 2600};
const char* const AXIS_TICK_TEXTS[] = {"4.25", "4.0", "3.5", "3.0", "2.6"};
const int16_t AXIS_LABEL_X = 0;
const int16_t AXIS_LABEL_WIDTH = CELL_BAR_X - 6;
const int16_t AXIS_LABEL_HEIGHT = 22;
const int16_t CELL_NUMBER_Y = CELL_BAR_Y + CELL_BAR_HEIGHT + 2;
/* Row 3: pack NTC tiles + ΔT tile */
const int16_t NTC_LABEL_Y = 298;
const int16_t NTC_TILE_X = 20;
const int16_t NTC_TILE_Y = 326;
const int16_t NTC_TILE_STEP = 128;
const int16_t NTC_TILE_WIDTH = 116;
const int16_t NTC_TILE_HEIGHT = 50;
const int16_t NTC_FRAME = 3;              // px of the hottest / coldest frame
const int16_t NTC_TEXT_DY = 5;
const int16_t DELTA_T_X = NTC_TILE_X + 5 * NTC_TILE_STEP;
const int16_t DELTA_T_WIDTH = 780 - DELTA_T_X;
/* Row 4: BMS_OK */
const int16_t SAFETY_LABEL_Y = 390;
const int16_t SAFETY_VALUE_X = 150;
const int16_t SAFETY_VALUE_Y = 384;
const int32_t SAFETY_OK_KEY = 1;
const int32_t SAFETY_TRIP_KEY = 0;

/* y pixel (page coordinates) of a cell voltage on the bar axis */
int16_t axisY(int32_t cell_mV)
{
    return (int16_t)(CELL_BAR_Y + CELL_BAR_HEIGHT -
                     (cell_mV - CELL_AXIS_MIN_mV) * CELL_BAR_HEIGHT / (CELL_AXIS_MAX_mV - CELL_AXIS_MIN_mV));
}

void showDashes(ValueText& text)
{
    text.showDashes();
    text.setRgb(RGB_STALE);
}

/* "CELL MAX  #n" label: cell number (1-based) and the colour of its bar */
void showCellLabel(ValueText& label, uint8_t cellId, uint32_t rgb)
{
    const int32_t key = cellId + 1;
    if (!label.isShowing(key))
    {
        char text[4];
        snprintf(text, sizeof(text), "%u", cellId + 1u);
        label.showText(key, text);
    }
    label.setRgb(rgb);
}

void showCellVoltage(ValueText& text, int32_t cell_mV)
{
    text.showNumber(cell_mV, 1000, 3, " V");
    text.setRgb(DashboardFormat::rgbForCellVoltage(cell_mV));
}
} // namespace

BatteryPage::BatteryPage()
    : labelCount(0)
{
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        ntcFrameRgb[i] = RGB_BACKGROUND;
    }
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

    setupStats();
    addLabel(T_LBL_CELLS, CELL_BAR_X, CELLS_LABEL_Y, 300);
    setupCells();
    setupCellAxes();
    addLabel(T_LBL_PACK_NTC, NTC_TILE_X, NTC_LABEL_Y, 300);
    addLabel(T_LBL_DELTA_T, DELTA_T_X, NTC_LABEL_Y, DELTA_T_WIDTH);
    setupNtcs();

    addLabel(T_LBL_SAFETY, MARGIN, SAFETY_LABEL_Y, SAFETY_VALUE_X - MARGIN);
    safetyText.setup(TypedText(T_WC_SMALL_L), SAFETY_VALUE_X, SAFETY_VALUE_Y, 150, 33, RGB_DANGER);
    add(safetyText);

    showBmsStale();
}

void BatteryPage::setupStats()
{
    addLabel(T_LBL_PACK, PACK_X, STATS_LABEL_Y, PACK_WIDTH);
    addLabel(T_LBL_CELL_AVG, AVG_X, STATS_LABEL_Y, STAT_WIDTH);
    cellMaxLabel.setup(TypedText(T_WC_CELL_MAX), MAX_X, STATS_LABEL_Y, STAT_WIDTH, 26, RGB_LABEL);
    cellMinLabel.setup(TypedText(T_WC_CELL_MIN), MIN_X, STATS_LABEL_Y, STAT_WIDTH, 26, RGB_LABEL);
    addLabel(T_LBL_CELL_DELTA, DELTA_X, STATS_LABEL_Y, STAT_WIDTH);
    add(cellMaxLabel);
    add(cellMinLabel);

    packVoltageText.setup(TypedText(T_WC_VALUE_L), PACK_X, STATS_VALUE_Y, PACK_WIDTH - 10, STATS_VALUE_HEIGHT,
                          RGB_TEXT);
    cellAvgText.setup(TypedText(T_WC_VALUE_L), AVG_X, STATS_VALUE_Y, STAT_WIDTH, STATS_VALUE_HEIGHT, RGB_TEXT);
    cellMaxText.setup(TypedText(T_WC_VALUE_L), MAX_X, STATS_VALUE_Y, STAT_WIDTH, STATS_VALUE_HEIGHT, RGB_TEXT);
    cellMinText.setup(TypedText(T_WC_VALUE_L), MIN_X, STATS_VALUE_Y, STAT_WIDTH, STATS_VALUE_HEIGHT, RGB_TEXT);
    cellDeltaText.setup(TypedText(T_WC_VALUE_L), DELTA_X, STATS_VALUE_Y, STAT_WIDTH, STATS_VALUE_HEIGHT, RGB_TEXT);
    add(packVoltageText);
    add(cellAvgText);
    add(cellMaxText);
    add(cellMinText);
    add(cellDeltaText);
}

void BatteryPage::setupCells()
{
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        cellBars[i].setup(CELL_BAR_X + i * CELL_BAR_STEP, CELL_BAR_Y, CELL_BAR_WIDTH, CELL_BAR_HEIGHT, Bar::VERTICAL,
                          0, CELL_AXIS_MAX_mV - CELL_AXIS_MIN_mV, 0);
        add(cellBars[i]);
    }
}

/* y axis: voltage ticks on the left, thin lines across the bars at the
 * inner ticks; x axis: cell number (series position 1..28) under each bar. */
void BatteryPage::setupCellAxes()
{
    for (int i = 0; i < AXIS_TICK_COUNT; i++)
    {
        const int16_t y = axisY(AXIS_TICKS_mV[i]);
        axisVoltages[i].setup(TypedText(T_WC_LABEL_R), AXIS_LABEL_X, y - AXIS_LABEL_HEIGHT / 2, AXIS_LABEL_WIDTH,
                              AXIS_LABEL_HEIGHT, RGB_LABEL);
        axisVoltages[i].showText(i, AXIS_TICK_TEXTS[i]);
        add(axisVoltages[i]);
        if (i > 0 && i < AXIS_TICK_COUNT - 1)
        {
            Box& line = axisGridLines[i - 1];
            line.setPosition(CELL_BAR_X, y, (DASHBOARD_CELL_COUNT - 1) * CELL_BAR_STEP + CELL_BAR_WIDTH, 1);
            line.setColor(color(RGB_BACKGROUND));
            add(line);
        }
    }
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        char text[4];
        snprintf(text, sizeof(text), "%u", (unsigned)(i + 1u));
        const int16_t x = CELL_BAR_X + i * CELL_BAR_STEP - (CELL_BAR_STEP - CELL_BAR_WIDTH) / 2;
        cellNumbers[i].setup(TypedText(T_WC_LABEL_C), x, CELL_NUMBER_Y, CELL_BAR_STEP, AXIS_LABEL_HEIGHT, RGB_LABEL);
        cellNumbers[i].showText((int32_t)i, text);
        add(cellNumbers[i]);
    }
}

void BatteryPage::setupNtcs()
{
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        const int16_t x = NTC_TILE_X + i * NTC_TILE_STEP;
        ntcFrames[i].setPosition(x - NTC_FRAME, NTC_TILE_Y - NTC_FRAME, NTC_TILE_WIDTH + 2 * NTC_FRAME,
                                 NTC_TILE_HEIGHT + 2 * NTC_FRAME);
        ntcFrames[i].setColor(color(RGB_BACKGROUND));
        add(ntcFrames[i]);
        ntcTiles[i].setPosition(x, NTC_TILE_Y, NTC_TILE_WIDTH, NTC_TILE_HEIGHT);
        ntcTiles[i].setColor(color(RGB_PANEL));
        add(ntcTiles[i]);
        ntcTexts[i].setup(TypedText(T_WC_VALUE_C), x, NTC_TILE_Y + NTC_TEXT_DY, NTC_TILE_WIDTH,
                          NTC_TILE_HEIGHT - NTC_TEXT_DY, RGB_TEXT);
        add(ntcTexts[i]);
    }
    deltaTTile.setPosition(DELTA_T_X, NTC_TILE_Y, DELTA_T_WIDTH, NTC_TILE_HEIGHT);
    deltaTTile.setColor(color(RGB_PANEL));
    add(deltaTTile);
    deltaTText.setup(TypedText(T_WC_VALUE_C), DELTA_T_X, NTC_TILE_Y + NTC_TEXT_DY, DELTA_T_WIDTH,
                     NTC_TILE_HEIGHT - NTC_TEXT_DY, RGB_TEXT);
    add(deltaTText);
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
}

void BatteryPage::updatePack(const DashboardData_t& data)
{
    if (!data.fresh.b_bms_data_fresh)
    {
        showDashes(packVoltageText);
        return;
    }
    const int32_t pack_mV = (int32_t)data.bms.ui32_pack_voltage_mV;
    packVoltageText.showNumber(pack_mV, 1000, 2, " V");
    packVoltageText.setRgb(DashboardFormat::rgbForPackVoltage(pack_mV));
}

void BatteryPage::updateCellStats(const DashboardBms_t& bms)
{
    const DashboardCellStats_t& stats = bms.cell_stats;
    const bool marked = stats.ui16_max_mV > stats.ui16_min_mV;

    cellAvgText.showNumber(stats.ui16_mean_mV, 1000, 3, " V");
    cellAvgText.setRgb(DashboardFormat::rgbForCellVoltage(stats.ui16_mean_mV));

    showCellLabel(cellMaxLabel, stats.ui8_max_cell_id,
                  marked ? DashboardFormat::rgbForCellBar(stats.ui16_max_mV, true, false) : RGB_LABEL);
    showCellVoltage(cellMaxText, stats.ui16_max_mV);
    showCellLabel(cellMinLabel, stats.ui8_min_cell_id,
                  marked ? DashboardFormat::rgbForCellBar(stats.ui16_min_mV, false, true) : RGB_LABEL);
    showCellVoltage(cellMinText, stats.ui16_min_mV);

    cellDeltaText.showNumber(stats.ui16_max_mV - stats.ui16_min_mV, 1, 0, " mV");
    cellDeltaText.setRgb(RGB_TEXT);
}

void BatteryPage::updateCellBars(const DashboardBms_t& bms)
{
    const DashboardCellStats_t& stats = bms.cell_stats;
    const bool marked = stats.ui16_max_mV > stats.ui16_min_mV;
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        const int32_t cell_mV = bms.ui16_cell_mV[i];
        int32_t height_mV = cell_mV - CELL_AXIS_MIN_mV;
        if (height_mV < CELL_BAR_MIN_STUB_mV)
        {
            height_mV = CELL_BAR_MIN_STUB_mV;
        }
        const bool highest = marked && (i == stats.ui8_max_cell_id);
        const bool lowest = marked && (i == stats.ui8_min_cell_id);
        const uint32_t rgb = DashboardFormat::rgbForCellBar(cell_mV, highest, lowest);
        cellBars[i].setValue(height_mV, rgb, rgb);
    }
}

void BatteryPage::updateNtcs(const DashboardBms_t& bms)
{
    const DashboardFormat::TempExtremes_t extremes =
        DashboardFormat::tempExtremes(bms.i16_pack_ntc_cC, DASHBOARD_PACK_NTC_COUNT);
    const bool marked = extremes.spread_cC > 0;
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
        uint32_t frameRgb = RGB_BACKGROUND;
        if (marked && i == extremes.hottest)
        {
            frameRgb = RGB_DANGER;
        }
        else if (marked && i == extremes.coldest)
        {
            frameRgb = RGB_MARK_LOW;
        }
        setNtcFrame(i, frameRgb);
    }

    if (extremes.validCount >= 2)
    {
        deltaTText.showNumber(extremes.spread_cC, 100, 0, "");
        deltaTText.setRgb(RGB_TEXT);
    }
    else
    {
        showDashes(deltaTText);
    }
}

void BatteryPage::setNtcFrame(uint32_t index, uint32_t rgb)
{
    if (ntcFrameRgb[index] == rgb)
    {
        return;
    }
    ntcFrameRgb[index] = rgb;
    ntcFrames[index].setColor(color(rgb));
    ntcFrames[index].invalidate();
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
    showDashes(cellAvgText);
    showDashes(cellMaxLabel);
    showDashes(cellMaxText);
    showDashes(cellMinLabel);
    showDashes(cellMinText);
    showDashes(cellDeltaText);
    for (uint32_t i = 0; i < DASHBOARD_CELL_COUNT; i++)
    {
        cellBars[i].clear();
    }
    for (uint32_t i = 0; i < DASHBOARD_PACK_NTC_COUNT; i++)
    {
        showDashes(ntcTexts[i]);
        setNtcFrame(i, RGB_BACKGROUND);
    }
    showDashes(deltaTText);
}
