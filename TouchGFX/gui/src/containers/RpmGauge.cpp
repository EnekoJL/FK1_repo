#include <gui/containers/RpmGauge.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <math.h>

using namespace touchgfx;

RpmGauge::RpmGauge()
    : targetRpm(0), shownRpm(0), stale(true), arcRgb(DashboardStyle::RGB_ACCENT)
{
}

float RpmGauge::angleForRpm(int32_t rpm)
{
    if (rpm < 0)
    {
        rpm = 0;
    }
    if (rpm > DASH_RPM_SCALE_MAX_rpm)
    {
        rpm = DASH_RPM_SCALE_MAX_rpm;
    }
    return START_ANGLE + (float)(END_ANGLE - START_ANGLE) * (float)rpm / (float)DASH_RPM_SCALE_MAX_rpm;
}

void RpmGauge::setup(int16_t centerX, int16_t centerY)
{
    setPosition(centerX - SIZE / 2, centerY - SIZE / 2, SIZE, SIZE);

    setupArc(track, trackPainter, TRACK_RADIUS, TRACK_WIDTH, 0, DASH_RPM_SCALE_MAX_rpm, DashboardStyle::RGB_TRACK);
    setupArc(zoneNormal, zoneNormalPainter, ZONE_RADIUS, ZONE_WIDTH,
             0, DASH_RPM_NOMINAL_rpm, DashboardStyle::RGB_ZONE_DIM);
    setupArc(zoneWarning, zoneWarningPainter, ZONE_RADIUS, ZONE_WIDTH,
             DASH_RPM_NOMINAL_rpm, DASH_RPM_MAX_rpm, DashboardStyle::RGB_WARNING);
    setupArc(zoneDanger, zoneDangerPainter, ZONE_RADIUS, ZONE_WIDTH,
             DASH_RPM_MAX_rpm, DASH_RPM_SCALE_MAX_rpm, DashboardStyle::RGB_DANGER);
    setupTicks();
    setupNumerals();

    // Value arcs start empty (start == end) and hidden until there is a value.
    setupArc(glowArc, glowPainter, TRACK_RADIUS, GLOW_WIDTH, 0, 0, arcRgb);
    glowArc.setAlpha(70);
    glowArc.setVisible(false);
    setupArc(valueArc, valuePainter, TRACK_RADIUS, TRACK_WIDTH, 0, 0, arcRgb);
    valueArc.setVisible(false);
}

void RpmGauge::setupArc(Circle& arc, PainterRGB565& painter, int16_t radius, int16_t width,
                        int32_t fromRpm, int32_t toRpm, uint32_t rgb)
{
    painter.setColor(DashboardStyle::color(rgb));
    arc.setPosition(0, 0, SIZE, SIZE);
    arc.setCircle(SIZE / 2, SIZE / 2, radius);
    arc.setLineWidth(width);
    arc.setArc(angleForRpm(fromRpm), angleForRpm(toRpm));
    arc.setCapPrecision(180);  // flat ends
    arc.setPainter(painter);
    add(arc);
}

void RpmGauge::setupTicks()
{
    majorTickPainter.setColor(DashboardStyle::color(DashboardStyle::RGB_TEXT));
    minorTickPainter.setColor(DashboardStyle::color(DashboardStyle::RGB_LABEL));

    const float center = SIZE / 2.0f;
    for (int i = 0; i < TICK_COUNT; i++)
    {
        const int32_t rpm = i * DASH_RPM_MINOR_TICK_rpm;
        const bool major = (rpm % DASH_RPM_MAJOR_TICK_rpm) == 0;
        const float outer = major ? MAJOR_TICK_OUTER_RADIUS : MINOR_TICK_OUTER_RADIUS;
        const float radians = angleForRpm(rpm) * 3.14159265f / 180.0f;
        const float dx = sinf(radians);
        const float dy = -cosf(radians);

        ticks[i].setPosition(0, 0, SIZE, SIZE);
        ticks[i].setStart(center + dx * TICK_INNER_RADIUS, center + dy * TICK_INNER_RADIUS);
        ticks[i].setEnd(center + dx * outer, center + dy * outer);
        ticks[i].setLineWidth(major ? 4 : 2);
        ticks[i].setPainter(major ? majorTickPainter : minorTickPainter);
        add(ticks[i]);
    }
}

void RpmGauge::setupNumerals()
{
    const int16_t boxWidth = 40;
    const int16_t boxHeight = 30;
    const float center = SIZE / 2.0f;
    for (int i = 0; i < NUMERAL_COUNT; i++)
    {
        const int32_t rpm = i * DASH_RPM_MAJOR_TICK_rpm;
        const float radians = angleForRpm(rpm) * 3.14159265f / 180.0f;
        const int16_t x = (int16_t)(center + sinf(radians) * NUMERAL_RADIUS) - boxWidth / 2;
        const int16_t y = (int16_t)(center - cosf(radians) * NUMERAL_RADIUS) - boxHeight / 2;
        numerals[i].setup(TypedText(T_WC_DIAL), x, y, boxWidth, boxHeight, DashboardStyle::RGB_LABEL);
        numerals[i].showNumber(i, 1, 0, "");
        add(numerals[i]);
    }
}

void RpmGauge::setTargetRpm(int32_t rpm)
{
    targetRpm = (rpm < 0) ? -rpm : rpm;
}

void RpmGauge::setStale(bool isStale)
{
    if (isStale == stale)
    {
        return;
    }
    stale = isStale;
    if (stale)
    {
        targetRpm = 0;
    }
    updateArcColor();
}

void RpmGauge::tick()
{
    const int32_t difference = targetRpm - shownRpm;
    if (difference == 0)
    {
        return;
    }
    if (difference > -SMOOTHING_DIVISOR && difference < SMOOTHING_DIVISOR)
    {
        shownRpm = targetRpm;
    }
    else
    {
        shownRpm += difference / SMOOTHING_DIVISOR;
    }

    const bool visible = shownRpm > 0;
    if (visible != valueArc.isVisible())
    {
        glowArc.invalidate();  // while visible, so hiding also clears it
        valueArc.invalidate();
        glowArc.setVisible(visible);
        valueArc.setVisible(visible);
        glowArc.invalidate();
        valueArc.invalidate();
    }
    updateArcColor();
    const float endAngle = angleForRpm(shownRpm);
    glowArc.updateArcEnd(endAngle);
    valueArc.updateArcEnd(endAngle);
}

void RpmGauge::updateArcColor()
{
    const uint32_t rgb = stale ? DashboardStyle::RGB_STALE : DashboardFormat::rgbForRpm(shownRpm);
    if (rgb == arcRgb)
    {
        return;
    }
    arcRgb = rgb;
    glowPainter.setColor(DashboardStyle::color(rgb));
    valuePainter.setColor(DashboardStyle::color(rgb));
    glowArc.invalidate();   // colour change: the whole arc, only at zone crossings
    valueArc.invalidate();
}
