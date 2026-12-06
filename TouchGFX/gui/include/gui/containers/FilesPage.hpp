/**
 * @file    FilesPage.hpp
 * @brief   FILES page (5th): the newest log files on the SD card (.bin),
 *          newest first, with start date / time in local time, duration and
 *          size; the file being recorded in red with "REC". Footer: SD logger
 *          state, write errors / dropped records and files on the card.
 *          Replaces the SYSTEM page (removed 2026-12-06, user).
 */
#ifndef FILESPAGE_HPP
#define FILESPAGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardData.hpp>

class FilesPage : public touchgfx::Container
{
public:
    FilesPage();

    void setup();
    void update(const DashboardData_t& data);

private:
    static const int LABEL_COUNT = 7;
    static const int COLUMN_COUNT = 5;   /* date, start, duration, size, REC */

    touchgfx::TextArea labels[LABEL_COUNT];
    int labelCount;
    touchgfx::TextArea noFilesText;
    touchgfx::Box divider;

    ValueText cells[DASHBOARD_FILE_ROWS][COLUMN_COUNT];
    ValueText sdStateText;
    ValueText sdErrorsText;
    ValueText totalText;

    /** List the rows show now: an unchanged list costs one memcmp per frame. */
    DashboardFiles_t shownFiles;
    bool rowsValid;

    touchgfx::TextArea& addLabel(touchgfx::TypedTextId textId, int16_t x, int16_t y, int16_t width);
    void updateRow(int row, const DashboardFiles_t& files);
    void updateLogger(const DashboardSystem_t& system);
    void updateTotal(const DashboardFiles_t& files);
};

#endif // FILESPAGE_HPP
