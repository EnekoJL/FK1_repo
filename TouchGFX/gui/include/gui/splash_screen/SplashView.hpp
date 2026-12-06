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
    /* Logo on the screen (make_logo_assets.py: LOGO_WIDTH 520 -> 520 x 297). */
    static const int16_t LOGO_WIDTH = 520;
    static const int16_t LOGO_HEIGHT = 297;
    static const int16_t LOGO_X = (800 - LOGO_WIDTH) / 2;
    static const int16_t LOGO_Y = 34;

    /* Wheel circles in logo pixels (printed by make_logo_assets.py). */
    static const int16_t LEFT_WHEEL_CX = 92;
    static const int16_t LEFT_WHEEL_CY = 200;
    static const int16_t LEFT_WHEEL_R = 94;
    static const int16_t RIGHT_WHEEL_CX = 436;
    static const int16_t RIGHT_WHEEL_CY = 213;
    static const int16_t RIGHT_WHEEL_R = 83;
    static const int16_t ARC_GAP = 7;     /* ring just outside the tyre */
    static const int16_t ARC_WIDTH = 4;

    static const int16_t EDGE_WIDTH = 48;     /* splash_edge.png */
    static const int16_t EDGE_OVERHANG = 12;
    static const int16_t GLINT_WIDTH = 160;   /* splash_glint.png */

    static const int16_t TITLE_Y = 351;
    static const int16_t TITLE_RISE = 18;     /* px the title slides up */
    static const int16_t LINE_Y = 401;
    static const int16_t LINE_WIDTH = 300;
    static const int16_t LINE_HEIGHT = 2;
    static const int16_t SUBTITLE_Y = 415;

    static const uint32_t CANVAS_BUFFER_SIZE = 8000;
    uint8_t canvasBuffer[CANVAS_BUFFER_SIZE];

    touchgfx::Circle wheelArc[2];
    touchgfx::PainterRGB565 wheelPainter[2];

    touchgfx::Container logoWindow;   /* clips the logo while it is revealed */
    touchgfx::Image logo;
    touchgfx::Image edge;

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

    void setupWheel(uint8_t index, int16_t cx, int16_t cy, int16_t radius);
    void animateWheels();
    void animateReveal();
    void animateGlint();
    void animateTexts();
    void animateFadeOut();
};

#endif // SPLASHVIEW_HPP
