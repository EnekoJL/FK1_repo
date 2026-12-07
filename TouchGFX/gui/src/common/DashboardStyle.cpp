#include <gui/common/DashboardStyle.hpp>

namespace DashboardStyle
{
namespace
{
Theme s_theme = THEME_DARK;

struct ThemePair
{
    uint32_t dark;
    uint32_t light;
};

/* Light palette: dark text on white, colours darkened so they keep their
 * contrast on a white background in sunlight. RGB_OK and RGB_REGEN share a
 * value, so one row covers both. */
const ThemePair LIGHT_MAP[] = {
    {RGB_BACKGROUND, 0xFFFFFF},
    {RGB_PANEL, 0xE6EAEE},
    {RGB_DIVIDER, 0xC0C8D0},
    {RGB_TEXT, 0x101418},
    {RGB_LABEL, 0x56606A},
    {RGB_ACCENT, 0x0077B6},
    {RGB_OK, 0x138A43},
    {RGB_WARNING, 0xC76E00},
    {RGB_DANGER, 0xD00000},
    {RGB_STALE, 0xA0A8B0},
    {RGB_TRACK, 0xDDE2E7},
    {RGB_ZONE_DIM, 0x9CC9D8},
    {RGB_MARK_HIGH, 0x4DB3E6},
    {RGB_MARK_LOW, 0x1A55C8},
    {RGB_GROUP_BATTERY, 0x1E5FD0},
    {RGB_GROUP_TEMPERATURES, 0x7B3FD0},
    {RGB_GROUP_MOTOR, 0xC2307A},
    {RGB_GROUP_CURRENTS, 0x0F8F80},
};
} // namespace

Theme getTheme()
{
    return s_theme;
}

void setTheme(Theme theme)
{
    s_theme = theme;
}

uint32_t themed(uint32_t rgb)
{
    if (s_theme == THEME_DARK)
    {
        return rgb;
    }
    for (unsigned i = 0; i < sizeof(LIGHT_MAP) / sizeof(LIGHT_MAP[0]); i++)
    {
        if (LIGHT_MAP[i].dark == rgb)
        {
            return LIGHT_MAP[i].light;
        }
    }
    return rgb;
}
} // namespace DashboardStyle
