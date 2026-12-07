/**
 * @file    DashboardStyle.hpp
 * @brief   Palette and layout constants. Colours are 0xRRGGBB; the display is
 *          RGB565, so keep them flat.
 *
 *          Themes (2026-12-06): the RGB_* constants are colour ROLES written
 *          with their dark-theme value. Every colour reaches the screen through
 *          color(), which applies themed(): identity in THEME_DARK, the light
 *          palette in THEME_LIGHT (DashboardStyle.cpp). A theme change rebuilds
 *          the screen (DashboardPresenter::requestToggleTheme), so no widget
 *          has to repaint itself. Boots in dark: nothing is stored in flash.
 */
#ifndef DASHBOARDSTYLE_HPP
#define DASHBOARDSTYLE_HPP

#include <stdint.h>
#include <touchgfx/Color.hpp>

namespace DashboardStyle
{
/* Palette */
static const uint32_t RGB_BACKGROUND = 0x000000;
static const uint32_t RGB_PANEL      = 0x14181D;
static const uint32_t RGB_DIVIDER    = 0x262E36;
static const uint32_t RGB_TEXT       = 0xFFFFFF;
static const uint32_t RGB_LABEL      = 0x8C96A0;
static const uint32_t RGB_ACCENT     = 0x00C8FF;   /* normal value / normal zone */
static const uint32_t RGB_OK         = 0x22D36B;
static const uint32_t RGB_REGEN      = 0x22D36B;   /* negative throttle / torque */
static const uint32_t RGB_WARNING    = 0xFFB000;
static const uint32_t RGB_DANGER     = 0xFF2A2A;
static const uint32_t RGB_STALE      = 0x4A525A;   /* "---" of a stale domain   */
static const uint32_t RGB_TRACK      = 0x1E252C;   /* empty part of bars / gauge */
static const uint32_t RGB_ZONE_DIM   = 0x1F4E5E;   /* normal zone band of the gauge */
/* BATTERY marks, blue tones (user, 2026-12-07: not red / green, which mean
 * danger / OK): highest cell bar; lowest cell bar and coldest NTC frame. */
static const uint32_t RGB_MARK_HIGH  = 0xA6E8FF;
static const uint32_t RGB_MARK_LOW   = 0x3D7BFF;
/* Same look in both themes (not in the light map): text on a red fill and the
 * dark phase of the alert banner blink. 0xFEFEFE renders as white in RGB565. */
static const uint32_t RGB_ON_FILL       = 0xFEFEFE;
static const uint32_t RGB_ALERT_BLINK   = 0x8A0000;

/* Data groups on MAX and POWERTRAIN (stripe + label colour). Never green /
 * amber / red: those mean OK / warning / danger on the values. */
static const uint32_t RGB_GROUP_BATTERY      = 0x4A8CFF;   /* blue   */
static const uint32_t RGB_GROUP_TEMPERATURES = 0xB070FF;   /* violet */
static const uint32_t RGB_GROUP_MOTOR        = 0xFF6EB4;   /* pink   */
static const uint32_t RGB_GROUP_CURRENTS     = 0x2DD4BF;   /* teal: currents; dq control on POWERTRAIN */

/* Grid of the grouped pages: 5 rows of label + value in PAGE_HEIGHT (416 px) */
static const int16_t GRID_COLUMN_WIDTH = 192;
static const int16_t GRID_ROW_STEP     = 83;
static const int16_t GRID_LABEL_Y      = 6;
static const int16_t GRID_VALUE_DY     = 22;
static const int16_t GRID_VALUE_HEIGHT = 42;
static const int16_t GRID_STRIPE_X     = 4;
static const int16_t GRID_STRIPE_WIDTH = 6;
static const int16_t GRID_STRIPE_Y     = 8;    /* from the label top ...                     */
static const int16_t GRID_STRIPE_BOTTOM = 70;  /* ... to the value bottom of the group's last row */

enum Theme
{
    THEME_DARK = 0,
    THEME_LIGHT
};

Theme getTheme();
void setTheme(Theme theme);

/** The colour of a role in the current theme (unknown colours unchanged). */
uint32_t themed(uint32_t rgb);

inline touchgfx::colortype color(uint32_t rgb)
{
    const uint32_t shown = themed(rgb);
    return touchgfx::Color::getColorFromRGB((shown >> 16) & 0xFFu, (shown >> 8) & 0xFFu, shown & 0xFFu);
}

/* Layout (800 x 480 landscape) */
static const int16_t SCREEN_WIDTH  = 800;
static const int16_t HEADER_HEIGHT = 64;
static const int16_t PAGE_HEIGHT   = 480 - HEADER_HEIGHT;
static const int16_t MARGIN        = 16;
} // namespace DashboardStyle

#endif // DASHBOARDSTYLE_HPP
