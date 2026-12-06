/**
 * @file    RpmGauge.hpp
 * @brief   Motorbike rev counter, 0..DASH_RPM_SCALE_MAX_rpm on a 240 degree arc,
 *          drawn only with canvas widgets (no images):
 *            - dark track arc, zone band (normal / amber / red),
 *            - ticks every 500 rpm (long every 1000) and numerals 0..7,
 *            - value arc + wider translucent "glow" arc in the zone colour.
 *          The shown value moves towards the real one with exponential
 *          smoothing on every tick; updateArcEnd() only invalidates the
 *          piece of arc that changed.
 */
#ifndef RPMGAUGE_HPP
#define RPMGAUGE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/Line.hpp>
#include <touchgfx/widgets/canvas/PainterRGB565.hpp>
#include <gui/common/ValueText.hpp>
#include <gui/model/DashboardLimits.hpp>

class RpmGauge : public touchgfx::Container
{
public:
    RpmGauge();

    /** centerX / centerY: centre of the dial in the parent's coordinates. */
    void setup(int16_t centerX, int16_t centerY);

    /** New real value (absolute rpm). */
    void setTargetRpm(int32_t rpm);

    /** Stale data: the arc goes back to 0 and is drawn dim. */
    void setStale(bool stale);

    /** Advances the smoothing one GUI tick and redraws the changed arc piece. */
    void tick();

    int32_t getShownRpm() const
    {
        return shownRpm;
    }

private:
    /* 2026-12-06: whole dial x 250 / 215 (torque bar removed, user) */
    static const int16_t TRACK_RADIUS = 205;
    static const int16_t TRACK_WIDTH = 28;
    static const int16_t GLOW_WIDTH = 44;
    static const int16_t ZONE_RADIUS = 228;
    static const int16_t ZONE_WIDTH = 7;
    static const int16_t TICK_INNER_RADIUS = 236;
    static const int16_t MAJOR_TICK_OUTER_RADIUS = 250;
    static const int16_t MINOR_TICK_OUTER_RADIUS = 244;
    static const int16_t NUMERAL_RADIUS = 169;
    static const int16_t SIZE = 2 * (MAJOR_TICK_OUTER_RADIUS + 4);
    static const int16_t START_ANGLE = -120;
    static const int16_t END_ANGLE = 120;
    static const int16_t SMOOTHING_DIVISOR = 5;   // shown += (target - shown) / 5 per tick
    static const int TICK_COUNT = DASH_RPM_SCALE_MAX_rpm / DASH_RPM_MINOR_TICK_rpm + 1;
    static const int NUMERAL_COUNT = DASH_RPM_SCALE_MAX_rpm / DASH_RPM_MAJOR_TICK_rpm + 1;

    touchgfx::Circle track;
    touchgfx::Circle zoneNormal;
    touchgfx::Circle zoneWarning;
    touchgfx::Circle zoneDanger;
    touchgfx::Circle glowArc;
    touchgfx::Circle valueArc;
    touchgfx::Line ticks[TICK_COUNT];
    ValueText numerals[NUMERAL_COUNT];

    touchgfx::PainterRGB565 trackPainter;
    touchgfx::PainterRGB565 zoneNormalPainter;
    touchgfx::PainterRGB565 zoneWarningPainter;
    touchgfx::PainterRGB565 zoneDangerPainter;
    touchgfx::PainterRGB565 majorTickPainter;
    touchgfx::PainterRGB565 minorTickPainter;
    touchgfx::PainterRGB565 glowPainter;
    touchgfx::PainterRGB565 valuePainter;

    int32_t targetRpm;
    int32_t shownRpm;
    bool stale;
    uint32_t arcRgb;

    static float angleForRpm(int32_t rpm);
    void setupArc(touchgfx::Circle& arc, touchgfx::PainterRGB565& painter, int16_t radius, int16_t width,
                  int32_t fromRpm, int32_t toRpm, uint32_t rgb);
    void setupTicks();
    void setupNumerals();
    void updateArcColor();
};

#endif // RPMGAUGE_HPP
