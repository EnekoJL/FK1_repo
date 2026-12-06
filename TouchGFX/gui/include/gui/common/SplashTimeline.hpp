#ifndef SPLASHTIMELINE_HPP
#define SPLASHTIMELINE_HPP

#include <stdint.h>

/**
 * Boot animation timeline: when each part of the splash moves, in frames
 * (TouchGFX ticks, 60 per second), and the integer easing used to move it.
 * Pure (no TouchGFX): tested on the PC by tools/gui_host_tests.sh.
 *
 * Progress values are in per mille: 0 = start, 1000 = end.
 *
 *   0.2 s  the green contour of the bike and the AMS letters is traced
 *          clockwise (sweep from the logo centre)
 *   1.3 s  the logo fills in white while the contour fades
 *   1.8 s  team name slides up, green line grows, "vX.Y.Z"
 *   3.8 s  fade to black -> dashboard at 4.2 s
 */
namespace SplashTimeline
{
static const uint16_t TICKS_PER_SECOND = 60;
static const uint16_t PROGRESS_MAX = 1000;

/** [startTick, endTick): progress goes 0 -> 1000 over it. */
struct Span
{
    uint16_t startTick;
    uint16_t endTick;
};

static const Span TRACE = {12, 72};
static const Span FILL = {78, 114};
static const Span TITLE = {108, 144};
static const Span LINE = {120, 156};
static const Span SUBTITLE = {138, 168};
static const Span FADE_OUT = {228, 252};

/** Tick at which the splash hands over to the dashboard. */
static const uint16_t END_TICK = 252;

/** Linear progress of tick in span: 0 before it, 1000 from its end on. */
uint16_t progress(uint16_t tick, const Span& span);

/** Fast start, soft stop. */
uint16_t easeOutCubic(uint16_t p);

/** Soft start and stop. */
uint16_t easeInOutCubic(uint16_t p);

/** from + (to - from) * p / 1000, rounded toward from. */
int32_t lerp(int32_t from, int32_t to, uint16_t p);

/** True once the splash should hand over to the dashboard. */
bool isFinished(uint16_t tick);
} // namespace SplashTimeline

#endif // SPLASHTIMELINE_HPP
