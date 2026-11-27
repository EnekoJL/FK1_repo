/**
 * @file    ValueText.hpp
 * @brief   Text area with one wildcard that only redraws when what it shows
 *          changes (value, "---" or colour). Keeps the render work at 60 fps
 *          down to the texts that really changed.
 */
#ifndef VALUETEXT_HPP
#define VALUETEXT_HPP

#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/TypedText.hpp>

class ValueText : public touchgfx::TextAreaWithOneWildcard
{
public:
    ValueText();

    void setup(const touchgfx::TypedText& typedText, int16_t x, int16_t y, int16_t width, int16_t height, uint32_t rgb);

    /** value / divisor with decimals and unit, e.g. showNumber(112437, 1000, 1, " V"). */
    void showNumber(int32_t value, int32_t divisor, uint8_t decimals, const char* unit);

    /** Shows "---". */
    void showDashes();

    /** For composite texts: true when the text for this key is already shown. */
    bool isShowing(int32_t key) const;

    /** Shows a caller-formatted UTF-8 text and remembers its key. */
    void showText(int32_t key, const char* utf8);

    /** Changes the colour (redraws only if it is different). */
    void setRgb(uint32_t rgb);

private:
    static const uint16_t BUFFER_SIZE = 24;

    touchgfx::Unicode::UnicodeChar buffer[BUFFER_SIZE];
    int32_t lastKey;
    bool hasKey;        // false while showing "---" or nothing
    bool showingDashes;
    uint32_t lastRgb;
};

#endif // VALUETEXT_HPP
