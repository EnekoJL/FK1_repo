/* Host-test stub of touchgfx/Color.hpp: the pure GUI helpers only need the type. */
#pragma once
#include <stdint.h>
namespace touchgfx
{
typedef uint16_t colortype;
struct Color
{
    static colortype getColorFromRGB(uint8_t r, uint8_t g, uint8_t b)
    {
        return (colortype)(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
    }
};
} // namespace touchgfx
