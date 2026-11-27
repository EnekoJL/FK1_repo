/**
 * @file    Bar.hpp
 * @brief   Horizontal or vertical bar made of two boxes (track + fill). No images.
 *
 *          The value range [minValue, maxValue] maps piecewise-linearly on the
 *          bar: [minValue, 0] -> [0, zeroPixel] and [0, maxValue] ->
 *          [zeroPixel, length]. So a bar can show a negative side (regen) with
 *          its own scale and colour. For a plain 0..max bar: minValue = 0,
 *          zeroPixel = 0. Pixels are measured from the left (horizontal) or
 *          from the bottom (vertical).
 */
#ifndef BAR_HPP
#define BAR_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>

class Bar : public touchgfx::Container
{
public:
    enum Orientation
    {
        HORIZONTAL,
        VERTICAL
    };

    Bar();

    void setup(int16_t x, int16_t y, int16_t width, int16_t height, Orientation orientation,
               int32_t minValue, int32_t maxValue, int16_t zeroPixel);

    /** Fills from the zero position to the value, in positiveRgb or negativeRgb. */
    void setValue(int32_t value, uint32_t positiveRgb, uint32_t negativeRgb);

    /** Empty bar (stale data). */
    void clear();

    /** Pixel position of a value along the bar (for markers). */
    int16_t pixelFor(int32_t value) const;

private:
    touchgfx::Box track;
    touchgfx::Box zeroLine;
    touchgfx::Box fill;
    Orientation orientation;
    int32_t minValue;
    int32_t maxValue;
    int16_t zeroPixel;
    int16_t length;
    int16_t lastFrom;
    int16_t lastTo;
    uint32_t lastRgb;

    void showFill(int16_t from, int16_t to, uint32_t rgb);
};

#endif // BAR_HPP
