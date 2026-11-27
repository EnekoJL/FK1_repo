#include <gui/common/ValueText.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>

using namespace touchgfx;

ValueText::ValueText()
    : lastKey(0), hasKey(false), showingDashes(false), lastRgb(0)
{
    buffer[0] = 0;
    setWildcard(buffer);
}

void ValueText::setup(const TypedText& typedText, int16_t x, int16_t y, int16_t width, int16_t height, uint32_t rgb)
{
    setTypedText(typedText);
    setPosition(x, y, width, height);
    lastRgb = rgb;
    setColor(DashboardStyle::color(rgb));
}

void ValueText::showNumber(int32_t value, int32_t divisor, uint8_t decimals, const char* unit)
{
    // Key = the value as it is shown, so a change below the shown resolution costs nothing.
    const int32_t key = DashboardFormat::scaled(value, divisor, decimals);
    if (isShowing(key))
    {
        return;
    }
    char text[BUFFER_SIZE];
    DashboardFormat::fixedPoint(text, BUFFER_SIZE, value, divisor, decimals, unit);
    showText(key, text);
}

void ValueText::showDashes()
{
    if (showingDashes)
    {
        return;
    }
    Unicode::strncpy(buffer, DashboardFormat::DASHES, BUFFER_SIZE);
    hasKey = false;
    showingDashes = true;
    invalidate();
}

bool ValueText::isShowing(int32_t key) const
{
    return hasKey && (lastKey == key);
}

void ValueText::showText(int32_t key, const char* utf8)
{
    Unicode::fromUTF8(reinterpret_cast<const uint8_t*>(utf8), buffer, BUFFER_SIZE);
    lastKey = key;
    hasKey = true;
    showingDashes = false;
    invalidate();
}

void ValueText::setRgb(uint32_t rgb)
{
    if (rgb == lastRgb)
    {
        return;
    }
    lastRgb = rgb;
    setColor(DashboardStyle::color(rgb));
    invalidate();
}
