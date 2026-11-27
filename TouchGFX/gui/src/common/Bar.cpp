#include <gui/common/Bar.hpp>
#include <gui/common/DashboardStyle.hpp>

using namespace touchgfx;

Bar::Bar()
    : orientation(HORIZONTAL), minValue(0), maxValue(1), zeroPixel(0), length(1),
      lastFrom(0), lastTo(0), lastRgb(0)
{
}

void Bar::setup(int16_t x, int16_t y, int16_t width, int16_t height, Orientation barOrientation,
                int32_t min, int32_t max, int16_t zeroPx)
{
    setPosition(x, y, width, height);
    orientation = barOrientation;
    minValue = min;
    maxValue = max;
    zeroPixel = zeroPx;
    length = (orientation == HORIZONTAL) ? width : height;

    track.setPosition(0, 0, width, height);
    track.setColor(DashboardStyle::color(DashboardStyle::RGB_TRACK));
    add(track);

    fill.setVisible(false);
    add(fill);

    if (minValue < 0)
    {
        if (orientation == HORIZONTAL)
        {
            zeroLine.setPosition(zeroPixel - 1, 0, 2, height);
        }
        else
        {
            zeroLine.setPosition(0, height - zeroPixel - 1, width, 2);
        }
        zeroLine.setColor(DashboardStyle::color(DashboardStyle::RGB_LABEL));
        add(zeroLine);
    }
}

int16_t Bar::pixelFor(int32_t value) const
{
    if (value <= minValue)
    {
        return 0;
    }
    if (value >= maxValue)
    {
        return length;
    }
    if (value < 0)
    {
        return (int16_t)(zeroPixel - (int32_t)zeroPixel * value / minValue);
    }
    return (int16_t)(zeroPixel + (int32_t)(length - zeroPixel) * value / maxValue);
}

void Bar::setValue(int32_t value, uint32_t positiveRgb, uint32_t negativeRgb)
{
    const int16_t valuePixel = pixelFor(value);
    if (valuePixel >= zeroPixel)
    {
        showFill(zeroPixel, valuePixel, positiveRgb);
    }
    else
    {
        showFill(valuePixel, zeroPixel, negativeRgb);
    }
}

void Bar::clear()
{
    showFill(zeroPixel, zeroPixel, lastRgb);
}

void Bar::showFill(int16_t from, int16_t to, uint32_t rgb)
{
    const bool sameColor = (rgb == lastRgb) || (from == to);
    if (from == lastFrom && to == lastTo && sameColor)
    {
        return;
    }

    fill.invalidate();  // old area
    lastFrom = from;
    lastTo = to;
    lastRgb = rgb;

    if (from == to)
    {
        fill.setVisible(false);
        return;
    }

    if (orientation == HORIZONTAL)
    {
        fill.setPosition(from, 0, to - from, getHeight());
    }
    else
    {
        fill.setPosition(0, getHeight() - to, getWidth(), to - from);
    }
    fill.setColor(DashboardStyle::color(rgb));
    fill.setVisible(true);
    fill.invalidate();  // new area
}
