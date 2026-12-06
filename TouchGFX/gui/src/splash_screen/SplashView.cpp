#include <gui/splash_screen/SplashView.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/common/SplashTimeline.hpp>
#include <images/BitmapDatabase.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/canvas_widget_renderer/CanvasWidgetRenderer.hpp>

extern "C"
{
#include "AMS_Version.h"   /* FW_VERSION_STRING (simulator: ../Core/Inc on its include path) */
}

using namespace SplashTimeline;
using DashboardStyle::color;

namespace
{
const uint8_t ALPHA_OPAQUE = 255;

uint8_t alphaFor(uint16_t p)
{
    return static_cast<uint8_t>(lerp(0, ALPHA_OPAQUE, p));
}
} // namespace

SplashView::SplashView()
    : tick(0),
      handedOver(false)
{
    CanvasWidgetRenderer::setupBuffer(canvasBuffer, CANVAS_BUFFER_SIZE);
}

void SplashView::setupWheel(uint8_t index, int16_t cx, int16_t cy, int16_t radius)
{
    const int16_t ringRadius = radius + ARC_GAP;
    const int16_t half = ringRadius + ARC_WIDTH;
    Circle& arc = wheelArc[index];
    arc.setPosition(LOGO_X + cx - half, LOGO_Y + cy - half, 2 * half, 2 * half);
    arc.setCircle(half, half, ringRadius);
    arc.setLineWidth(ARC_WIDTH);
    arc.setArc(0, 0);
    arc.setCapPrecision(180);
    wheelPainter[index].setColor(color(DashboardStyle::RGB_ACCENT));
    arc.setPainter(wheelPainter[index]);
    arc.setVisible(false);
    add(arc);
}

void SplashView::setupScreen()
{
    SplashViewBase::setupScreen();
    __background.setColor(color(DashboardStyle::RGB_BACKGROUND));
    background.setColor(color(DashboardStyle::RGB_BACKGROUND));

    setupWheel(0, LEFT_WHEEL_CX, LEFT_WHEEL_CY, LEFT_WHEEL_R);
    setupWheel(1, RIGHT_WHEEL_CX, RIGHT_WHEEL_CY, RIGHT_WHEEL_R);

    logoWindow.setPosition(LOGO_X, LOGO_Y, 0, LOGO_HEIGHT);
    logo.setBitmap(Bitmap(BITMAP_SPLASH_LOGO_ID));
    logo.setXY(0, 0);
    logoWindow.add(logo);
    add(logoWindow);

    edge.setBitmap(Bitmap(BITMAP_SPLASH_EDGE_ID));
    edge.setXY(LOGO_X - EDGE_WIDTH / 2, LOGO_Y - EDGE_OVERHANG);
    edge.setVisible(false);
    add(edge);

    glintWindow.setPosition(LOGO_X, LOGO_Y, LOGO_WIDTH, LOGO_HEIGHT);
    glint.setBitmap(Bitmap(BITMAP_SPLASH_GLINT_ID));
    glint.setXY(-GLINT_WIDTH, 0);
    mask.setBitmap(Bitmap(BITMAP_SPLASH_MASK_ID));
    mask.setXY(0, 0);
    glintWindow.add(glint);
    glintWindow.add(mask);
    glintWindow.setVisible(false);
    add(glintWindow);

    title.setTypedText(TypedText(T_SPLASH_TITLE));
    title.setColor(color(DashboardStyle::RGB_TEXT));
    title.resizeToCurrentText();
    title.setXY((800 - title.getWidth()) / 2, TITLE_Y + TITLE_RISE);
    title.setAlpha(0);
    add(title);

    line.setPosition(800 / 2, LINE_Y, 0, LINE_HEIGHT);
    line.setColor(color(DashboardStyle::RGB_ACCENT));
    add(line);

    Unicode::strncpy(subtitleBuffer, FW_VERSION_STRING, SUBTITLE_BUFFER_SIZE);
    subtitleBuffer[SUBTITLE_BUFFER_SIZE - 1] = 0;
    subtitle.setTypedText(TypedText(T_SPLASH_SUBTITLE));
    subtitle.setWildcard(subtitleBuffer);
    subtitle.setColor(color(DashboardStyle::RGB_LABEL));
    subtitle.resizeToCurrentText();
    subtitle.setXY((800 - subtitle.getWidth()) / 2, SUBTITLE_Y);
    subtitle.setAlpha(0);
    add(subtitle);

    fadeOut.setPosition(0, 0, 800, 480);
    fadeOut.setColor(color(DashboardStyle::RGB_BACKGROUND));
    fadeOut.setAlpha(0);
    fadeOut.setVisible(false);
    add(fadeOut);
}

void SplashView::tearDownScreen()
{
    SplashViewBase::tearDownScreen();
}

void SplashView::handleTickEvent()
{
    if (handedOver)
    {
        return;
    }
    tick++;
    animateWheels();
    animateReveal();
    animateGlint();
    animateTexts();
    animateFadeOut();
    if (isFinished(tick))
    {
        handedOver = true;
        presenter->splashFinished();
    }
}

/* Cyan rings draw both wheels clockwise from the top, then fade away
 * while the bike is revealed over them. */
void SplashView::animateWheels()
{
    if (tick < WHEELS.startTick || tick > ARCS_FADE.endTick)
    {
        return;
    }
    const int16_t angle = static_cast<int16_t>(lerp(0, 360, easeInOutCubic(progress(tick, WHEELS))));
    const uint8_t alpha = static_cast<uint8_t>(ALPHA_OPAQUE - alphaFor(progress(tick, ARCS_FADE)));
    for (uint8_t i = 0; i < 2; i++)
    {
        Circle& arc = wheelArc[i];
        if (alpha == 0)
        {
            arc.setVisible(false);
            arc.invalidate();
            continue;
        }
        arc.setVisible(angle > 0);
        if (arc.getAlpha() != alpha)
        {
            arc.setAlpha(alpha);
            arc.invalidate();
        }
        if (tick <= WHEELS.endTick)
        {
            arc.updateArc(0, static_cast<int>(angle));
        }
    }
}

/* Logo revealed left -> right by growing the clipping window; the light edge
 * rides on its border and fades out at the end. */
void SplashView::animateReveal()
{
    if (tick < REVEAL.startTick || tick > REVEAL.endTick + 1)
    {
        return;
    }
    const uint16_t p = progress(tick, REVEAL);
    const int16_t oldWidth = logoWindow.getWidth();
    const int16_t width = static_cast<int16_t>(lerp(0, LOGO_WIDTH, easeInOutCubic(p)));
    if (width != oldWidth)
    {
        logoWindow.setWidth(width);
        Rect strip(oldWidth, 0, width - oldWidth, LOGO_HEIGHT);
        logoWindow.invalidateRect(strip);
    }

    const bool showEdge = (p < PROGRESS_MAX);
    edge.invalidate();
    edge.setVisible(showEdge);
    if (showEdge)
    {
        edge.moveTo(LOGO_X + width - EDGE_WIDTH / 2, LOGO_Y - EDGE_OVERHANG);
        /* Fades over the last 15 % of the wipe. */
        const uint16_t tail = (p > 850) ? static_cast<uint16_t>((p - 850) * PROGRESS_MAX / 150) : 0;
        edge.setAlpha(static_cast<uint8_t>(ALPHA_OPAQUE - alphaFor(tail)));
        edge.invalidate();
    }
}

/* A cyan band sweeps over the bike. The inverse mask above it hides the band
 * outside the bike and inside the AMS letters. */
void SplashView::animateGlint()
{
    if (tick < GLINT.startTick || tick > GLINT.endTick + 1)
    {
        return;
    }
    const uint16_t p = progress(tick, GLINT);
    if (p >= PROGRESS_MAX)
    {
        glintWindow.setVisible(false);
        glintWindow.invalidate();
        return;
    }
    glintWindow.setVisible(true);
    const int16_t x = static_cast<int16_t>(lerp(-GLINT_WIDTH, LOGO_WIDTH, easeInOutCubic(p)));
    glint.moveTo(x, 0);
    /* The mask must be redrawn wherever the band was and is. */
    Rect band(x - GLINT_WIDTH, 0, 3 * GLINT_WIDTH, LOGO_HEIGHT);
    glintWindow.invalidateRect(band);
}

/* Team name slides up and fades in, the cyan line grows from the centre,
 * then "FK1 . vX.Y.Z". */
void SplashView::animateTexts()
{
    if (tick >= TITLE.startTick && tick <= TITLE.endTick)
    {
        const uint16_t p = easeOutCubic(progress(tick, TITLE));
        title.invalidate();
        title.setAlpha(alphaFor(p));
        title.moveTo(title.getX(), static_cast<int16_t>(lerp(TITLE_Y + TITLE_RISE, TITLE_Y, p)));
        title.invalidate();
    }
    if (tick >= LINE.startTick && tick <= LINE.endTick)
    {
        const int16_t width = static_cast<int16_t>(lerp(0, LINE_WIDTH, easeOutCubic(progress(tick, LINE))));
        line.invalidate();
        line.setPosition((800 - width) / 2, LINE_Y, width, LINE_HEIGHT);
        line.invalidate();
    }
    if (tick >= SUBTITLE.startTick && tick <= SUBTITLE.endTick)
    {
        subtitle.setAlpha(alphaFor(progress(tick, SUBTITLE)));
        subtitle.invalidate();
    }
}

void SplashView::animateFadeOut()
{
    if (tick < FADE_OUT.startTick || tick > FADE_OUT.endTick)
    {
        return;
    }
    fadeOut.setVisible(true);
    fadeOut.setAlpha(alphaFor(progress(tick, FADE_OUT)));
    fadeOut.invalidate();
}
