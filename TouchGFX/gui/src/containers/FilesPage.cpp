#include <gui/containers/FilesPage.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <stdio.h>
#include <string.h>

using namespace touchgfx;
using namespace DashboardStyle;

namespace
{
/* 8 rows of ValueSmall (34 px) every 38 px, footer below (page = 416 px). */
const int16_t HEADER_Y = 6;
const int16_t ROW_Y = 34;
const int16_t ROW_STEP = 38;
const int16_t ROW_HEIGHT = 34;
const int16_t DIVIDER_Y = 346;
const int16_t FOOTER_LABEL_Y = 352;
const int16_t FOOTER_VALUE_Y = 376;

enum Column
{
    COL_DATE = 0,
    COL_START = 1,
    COL_DURATION = 2,
    COL_SIZE = 3,
    COL_REC = 4
};
const int16_t COLUMN_X[] = {MARGIN, 176, 326, 496, 676};
const int16_t COLUMN_WIDTH[] = {150, 140, 160, 170, 108};

const int16_t FOOTER_X[] = {MARGIN, 250, 560};
const int16_t FOOTER_WIDTH[] = {220, 300, 224};

/* Keys of the SD state texts (ValueText redraws only when the key changes). */
enum SdStateKey
{
    SD_KEY_OFF = 0,
    SD_KEY_WAITING = 1,
    SD_KEY_RECORDING = 2
};

void showIfChanged(ValueText& text, const char* utf8)
{
    const int32_t key = DashboardFormat::textKey(utf8);
    if (!text.isShowing(key))
    {
        text.showText(key, utf8);
    }
}

/** Start date / time of a file: UTC in the name -> local time. */
DashboardFormat::DateTime_t localStart(const DashboardFile_t& file)
{
    DashboardFormat::DateTime_t utc;
    utc.year = file.ui16_year;
    utc.month = file.ui8_month;
    utc.day = file.ui8_day;
    utc.hour = file.ui8_hour;
    utc.minute = file.ui8_minute;
    utc.second = file.ui8_second;
    return DashboardFormat::shiftHours(utc, DASH_LOCAL_UTC_OFFSET_h);
}
} // namespace

FilesPage::FilesPage()
    : labelCount(0), rowsValid(false)
{
    memset(&shownFiles, 0, sizeof(shownFiles));
}

TextArea& FilesPage::addLabel(TypedTextId textId, int16_t x, int16_t y, int16_t width)
{
    TextArea& label = labels[labelCount++];
    label.setTypedText(TypedText(textId));
    label.setPosition(x, y, width, 26);
    label.setColor(color(RGB_LABEL));
    add(label);
    return label;
}

void FilesPage::setup()
{
    setPosition(0, 0, SCREEN_WIDTH, PAGE_HEIGHT);

    addLabel(T_LBL_FILE_DATE, COLUMN_X[COL_DATE], HEADER_Y, COLUMN_WIDTH[COL_DATE]);
    addLabel(T_LBL_FILE_START, COLUMN_X[COL_START], HEADER_Y, COLUMN_WIDTH[COL_START]);
    addLabel(T_LBL_FILE_DURATION, COLUMN_X[COL_DURATION], HEADER_Y, COLUMN_WIDTH[COL_DURATION]);
    addLabel(T_LBL_FILE_SIZE, COLUMN_X[COL_SIZE], HEADER_Y, COLUMN_WIDTH[COL_SIZE]);

    for (int row = 0; row < DASHBOARD_FILE_ROWS; row++)
    {
        for (int col = 0; col < COLUMN_COUNT; col++)
        {
            ValueText& cell = cells[row][col];
            cell.setup(TypedText(T_WC_SMALL_L), COLUMN_X[col], (int16_t)(ROW_Y + row * ROW_STEP),
                       COLUMN_WIDTH[col], ROW_HEIGHT, RGB_TEXT);
            add(cell);
        }
    }

    noFilesText.setTypedText(TypedText(T_LBL_FILES_NONE));
    noFilesText.setPosition(MARGIN, ROW_Y + 4, SCREEN_WIDTH - 2 * MARGIN, 26);
    noFilesText.setColor(color(RGB_LABEL));
    add(noFilesText);

    divider.setPosition(MARGIN, DIVIDER_Y, SCREEN_WIDTH - 2 * MARGIN, 1);
    divider.setColor(color(RGB_DIVIDER));
    add(divider);

    addLabel(T_LBL_SD, FOOTER_X[0], FOOTER_LABEL_Y, FOOTER_WIDTH[0]);
    addLabel(T_LBL_SD_ERRORS, FOOTER_X[1], FOOTER_LABEL_Y, FOOTER_WIDTH[1]);
    addLabel(T_LBL_FILES_TOTAL, FOOTER_X[2], FOOTER_LABEL_Y, FOOTER_WIDTH[2]);
    sdStateText.setup(TypedText(T_WC_SMALL_L), FOOTER_X[0], FOOTER_VALUE_Y, FOOTER_WIDTH[0], ROW_HEIGHT, RGB_LABEL);
    sdErrorsText.setup(TypedText(T_WC_SMALL_L), FOOTER_X[1], FOOTER_VALUE_Y, FOOTER_WIDTH[1], ROW_HEIGHT, RGB_TEXT);
    totalText.setup(TypedText(T_WC_SMALL_L), FOOTER_X[2], FOOTER_VALUE_Y, FOOTER_WIDTH[2], ROW_HEIGHT, RGB_TEXT);
    add(sdStateText);
    add(sdErrorsText);
    add(totalText);
}

void FilesPage::update(const DashboardData_t& data)
{
    const DashboardFiles_t& files = data.files;
    // The list changes about once a second (recording row) or never: skip the
    // ~40 snprintf + compares of the rows when it is the same as last frame.
    if (!rowsValid || memcmp(&files, &shownFiles, sizeof(files)) != 0)
    {
        for (int row = 0; row < DASHBOARD_FILE_ROWS; row++)
        {
            updateRow(row, files);
        }
        shownFiles = files;
        rowsValid = true;
    }
    const bool none = (files.ui8_count == 0u);
    if (noFilesText.isVisible() != none)
    {
        noFilesText.setVisible(none);
        noFilesText.invalidate();
    }
    updateLogger(data.system);
    updateTotal(files);
}

void FilesPage::updateRow(int row, const DashboardFiles_t& files)
{
    ValueText* cell = cells[row];
    if (row >= files.ui8_count)
    {
        for (int col = 0; col < COLUMN_COUNT; col++)
        {
            showIfChanged(cell[col], "");
        }
        return;
    }

    const DashboardFile_t& file = files.entries[row];
    char text[24];
    if (file.b_has_time)
    {
        const DashboardFormat::DateTime_t local = localStart(file);
        snprintf(text, sizeof(text), "%02u/%02u/%02u", local.day, local.month, (unsigned)(local.year % 100u));
        showIfChanged(cell[COL_DATE], text);
        snprintf(text, sizeof(text), "%02u:%02u:%02u", local.hour, local.minute, local.second);
        showIfChanged(cell[COL_START], text);
    }
    else
    {
        showIfChanged(cell[COL_DATE], "SESSION");   // no GPS date: session_NNN.bin
        snprintf(text, sizeof(text), "#%03u", file.ui16_index);
        showIfChanged(cell[COL_START], text);
    }

    if (file.e_duration == DASHBOARD_FILE_DURATION_NONE)
    {
        showIfChanged(cell[COL_DURATION], DashboardFormat::DASHES);
    }
    else
    {
        DashboardFormat::duration(text, sizeof(text), file.ui32_duration_s,
                                  file.e_duration == DASHBOARD_FILE_DURATION_ESTIMATED);
        showIfChanged(cell[COL_DURATION], text);
    }
    DashboardFormat::fileSize(text, sizeof(text), file.ui32_size_B);
    showIfChanged(cell[COL_SIZE], text);
    showIfChanged(cell[COL_REC], file.b_recording ? "REC" : "");

    const uint32_t rgb = file.b_recording ? RGB_DANGER : RGB_TEXT;
    for (int col = 0; col < COLUMN_COUNT; col++)
    {
        cell[col].setRgb(rgb);
    }
    if (!file.b_recording && file.e_duration == DASHBOARD_FILE_DURATION_ESTIMATED)
    {
        cell[COL_DURATION].setRgb(RGB_LABEL);   // estimate from the size: grey
    }
}

void FilesPage::updateLogger(const DashboardSystem_t& system)
{
    if (system.b_recording)
    {
        if (!sdStateText.isShowing(SD_KEY_RECORDING))
        {
            sdStateText.showText(SD_KEY_RECORDING, "REC");
        }
        sdStateText.setRgb(RGB_DANGER);
    }
    else if (system.b_record_armed)
    {
        if (!sdStateText.isShowing(SD_KEY_WAITING))
        {
            sdStateText.showText(SD_KEY_WAITING, "NO CARD");  // armed, logger not running
        }
        sdStateText.setRgb(RGB_WARNING);
    }
    else
    {
        if (!sdStateText.isShowing(SD_KEY_OFF))
        {
            sdStateText.showText(SD_KEY_OFF, "OFF");
        }
        sdStateText.setRgb(RGB_LABEL);
    }

    // Both counters in one text; the key changes whenever either changes.
    const int32_t key = (int32_t)(system.ui32_sd_dropped_records * 256u + system.ui8_sd_write_errors);
    if (!sdErrorsText.isShowing(key))
    {
        char text[24];
        snprintf(text, sizeof(text), "%u / %lu", system.ui8_sd_write_errors,
                 (unsigned long)system.ui32_sd_dropped_records);
        sdErrorsText.showText(key, text);
    }
    const bool problems = (system.ui8_sd_write_errors != 0u) || (system.ui32_sd_dropped_records != 0u);
    sdErrorsText.setRgb(problems ? RGB_WARNING : RGB_TEXT);
}

void FilesPage::updateTotal(const DashboardFiles_t& files)
{
    const int32_t key = files.ui16_total_files;
    if (!totalText.isShowing(key))
    {
        char text[12];
        snprintf(text, sizeof(text), "%u", files.ui16_total_files);
        totalText.showText(key, text);
    }
}
