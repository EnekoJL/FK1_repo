#ifndef SPLASHVIEW_HPP
#define SPLASHVIEW_HPP

#include <gui_generated/splash_screen/SplashViewBase.hpp>
#include <gui/splash_screen/SplashPresenter.hpp>
#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/Image.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/PainterRGB565.hpp>

/**
 * Boot animation (start screen, about 6 s, always played in full), then the
 * dashboard. Timeline and easing: gui/common/SplashTimeline.hpp.
 * Images: TouchGFX/tools/make_logo_assets.py builds them from
 * logos/AMS Logo Blanco.png (re-run it after changing the logo).
 * Only the GUI waits: data, BMS and SD logging run from power-on.
 */
class SplashView : public SplashViewBase
{
public:
    SplashView();
    virtual ~SplashView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();

protected:
    /* Team colours (user, 2026-12-06); same values in make_logo_assets.py. */
    static const uint32_t TEAM_GREEN = 0x66CC33;   /* Kawasaki green   */
    static const uint32_t TEAM_PINK = 0xFF1A8C;    /* racing fuchsia   */

    /* Logo on the screen (make_logo_assets.py: LOGO_WIDTH 520 -> 520 x 297). */
    static const int16_t LOGO_WIDTH = 520;
    static const int16_t LOGO_HEIGHT = 297;
    static const int16_t LOGO_X = (800 - LOGO_WIDTH) / 2;
    static const int16_t LOGO_Y = 34;

    /* splash_outline.png: the logo contour, OUTLINE_MARGIN px larger per side. */
    static const int16_t OUTLINE_MARGIN = 4;
    static const int16_t OUTLINE_WIDTH = LOGO_WIDTH + 2 * OUTLINE_MARGIN;
    static const int16_t OUTLINE_HEIGHT = LOGO_HEIGHT + 2 * OUTLINE_MARGIN;
    /* Centre of the clockwise trace sweep, in outline pixels, and a radius
     * that reaches every corner of the outline image. */
    static const int16_t TRACE_CX = OUTLINE_WIDTH / 2;
    static const int16_t TRACE_CY = 160;
    static const int16_t TRACE_RADIUS = 312;

    static const int16_t GLINT_WIDTH = 160;   /* splash_glint.png */

    static const int16_t TITLE_Y = 351;
    static const int16_t TITLE_RISE = 18;     /* px the title slides up */
    static const int16_t LINE_Y = 401;
    static const int16_t LINE_WIDTH = 300;
    static const int16_t LINE_HEIGHT = 2;
    static const int16_t SUBTITLE_Y = 415;

    static const uint32_t CANVAS_BUFFER_SIZE = 8000;
    uint8_t canvasBuffer[CANVAS_BUFFER_SIZE];

    /* Trace: the green outline, hidden by a black pie (the part not traced
     * yet) that shrinks clockwise. The window clips the pie. */
    touchgfx::Container traceWindow;
    touchgfx::Image outline;
    touchgfx::Circle traceCover;
    touchgfx::PainterRGB565 traceCoverPainter;

    touchgfx::Image logo;

    touchgfx::Container glintWindow;  /* glint + inverse mask, only in GLINT */
    touchgfx::Image glint;
    touchgfx::Image mask;

    touchgfx::TextArea title;
    touchgfx::Box line;
    touchgfx::TextAreaWithOneWildcard subtitle;
    static const uint16_t SUBTITLE_BUFFER_SIZE = 16;
    touchgfx::Unicode::UnicodeChar subtitleBuffer[SUBTITLE_BUFFER_SIZE];

    touchgfx::Box fadeOut;

    uint16_t tick;
    bool handedOver;

    void setupTrace();
    void setupTexts();
    void animateTrace();
    void animateFill();
    void animateGlint();
    void animateTexts();
    void animateFadeOut();
};

#endif // SPLASHVIEW_HPP
