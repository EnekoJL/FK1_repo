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
const int16_t FULL_TURN_DEG = 360;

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

void SplashView::setupScreen()
{
    SplashViewBase::setupScreen();
    __background.setColor(color(DashboardStyle::RGB_BACKGROUND));
    background.setColor(color(DashboardStyle::RGB_BACKGROUND));

    setupTrace();

    logo.setBitmap(Bitmap(BITMAP_SPLASH_LOGO_ID));
    logo.setXY(LOGO_X, LOGO_Y);
    logo.setAlpha(0);
    logo.setVisible(false);
    add(logo);

    glintWindow.setPosition(LOGO_X, LOGO_Y, LOGO_WIDTH, LOGO_HEIGHT);
    glint.setBitmap(Bitmap(BITMAP_SPLASH_GLINT_ID));
    glint.setXY(-GLINT_WIDTH, 0);
    mask.setBitmap(Bitmap(BITMAP_SPLASH_MASK_ID));
    mask.setXY(0, 0);
    glintWindow.add(glint);
    glintWindow.add(mask);
    glintWindow.setVisible(false);
    add(glintWindow);

    setupTexts();

    fadeOut.setPosition(0, 0, 800, 480);
    fadeOut.setColor(color(DashboardStyle::RGB_BACKGROUND));
    fadeOut.setAlpha(0);
    fadeOut.setVisible(false);
    add(fadeOut);
}

/* Green outline under a filled black pie that covers all of it at first. */
void SplashView::setupTrace()
{
    traceWindow.setPosition(LOGO_X - OUTLINE_MARGIN, LOGO_Y - OUTLINE_MARGIN, OUTLINE_WIDTH, OUTLINE_HEIGHT);
    outline.setBitmap(Bitmap(BITMAP_SPLASH_OUTLINE_ID));
    outline.setXY(0, 0);
    traceWindow.add(outline);

    traceCover.setPosition(TRACE_CX - TRACE_RADIUS, TRACE_CY - TRACE_RADIUS, 2 * TRACE_RADIUS, 2 * TRACE_RADIUS);
    traceCover.setCircle(TRACE_RADIUS, TRACE_RADIUS, TRACE_RADIUS);
    traceCover.setLineWidth(0);   /* filled: a pie slice */
    traceCover.setArc(0, FULL_TURN_DEG);
    traceCoverPainter.setColor(color(DashboardStyle::RGB_BACKGROUND));
    traceCover.setPainter(traceCoverPainter);
    traceWindow.add(traceCover);
    add(traceWindow);
}

void SplashView::setupTexts()
{
    title.setTypedText(TypedText(T_SPLASH_TITLE));
    title.setColor(color(DashboardStyle::RGB_TEXT));
    title.resizeToCurrentText();
    title.setXY((800 - title.getWidth()) / 2, TITLE_Y + TITLE_RISE);
    title.setAlpha(0);
    add(title);

    line.setPosition(800 / 2, LINE_Y, 0, LINE_HEIGHT);
    line.setColor(color(TEAM_GREEN));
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
    animateTrace();
    animateFill();
    animateGlint();
    animateTexts();
    animateFadeOut();
    if (isFinished(tick))
    {
        handedOver = true;
        presenter->splashFinished();
    }
}

/* The black pie shrinks clockwise from 12 o'clock and uncovers the contour
 * of the bike and the letters. */
void SplashView::animateTrace()
{
    if (tick < TRACE.startTick || tick > TRACE.endTick)
    {
        return;
    }
    const int16_t angle = static_cast<int16_t>(lerp(0, FULL_TURN_DEG, easeInOutCubic(progress(tick, TRACE))));
    if (angle >= FULL_TURN_DEG)
    {
        traceCover.setVisible(false);
        traceCover.invalidate();
        return;
    }
    traceCover.updateArc(static_cast<int>(angle), static_cast<int>(FULL_TURN_DEG));
}

/* The white logo fades in over the contour, which fades out. */
void SplashView::animateFill()
{
    if (tick < FILL.startTick || tick > FILL.endTick)
    {
        return;
    }
    const uint16_t p = easeInOutCubic(progress(tick, FILL));
    logo.setVisible(true);
    logo.setAlpha(alphaFor(p));
    outline.setAlpha(static_cast<uint8_t>(ALPHA_OPAQUE - alphaFor(p)));
    if (p >= PROGRESS_MAX)
    {
        traceWindow.setVisible(false);
    }
    traceWindow.invalidate();
}

/* A pink band sweeps over the bike. The inverse mask above it hides the band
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

/* Team name slides up and fades in, the green line grows from the centre,
 * then the firmware version. */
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
