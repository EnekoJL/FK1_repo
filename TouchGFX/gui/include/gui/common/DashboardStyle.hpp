/**
 * @file    DashboardStyle.hpp
 * @brief   Palette and layout constants. Dark theme, high contrast for sunlight.
 *          Colours are 0xRRGGBB; the display is RGB565, so keep them flat.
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

inline touchgfx::colortype color(uint32_t rgb)
{
    return touchgfx::Color::getColorFromRGB((rgb >> 16) & 0xFFu, (rgb >> 8) & 0xFFu, rgb & 0xFFu);
}

/* Layout (800 x 480 landscape) */
static const int16_t SCREEN_WIDTH  = 800;
static const int16_t HEADER_HEIGHT = 64;
static const int16_t PAGE_HEIGHT   = 480 - HEADER_HEIGHT;
static const int16_t MARGIN        = 16;
} // namespace DashboardStyle

#endif // DASHBOARDSTYLE_HPP
