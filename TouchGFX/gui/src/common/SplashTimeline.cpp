#include <gui/common/SplashTimeline.hpp>

namespace SplashTimeline
{
uint16_t progress(uint16_t tick, const Span& span)
{
    if (tick <= span.startTick || span.endTick <= span.startTick)
    {
        return (tick >= span.endTick) ? PROGRESS_MAX : 0;
    }
    if (tick >= span.endTick)
    {
        return PROGRESS_MAX;
    }
    return static_cast<uint16_t>((static_cast<uint32_t>(tick - span.startTick) * PROGRESS_MAX) /
                                 static_cast<uint32_t>(span.endTick - span.startTick));
}

static uint16_t clampProgress(uint16_t p)
{
    return (p > PROGRESS_MAX) ? PROGRESS_MAX : p;
}

uint16_t easeOutCubic(uint16_t p)
{
    const uint64_t rest = PROGRESS_MAX - clampProgress(p);
    return static_cast<uint16_t>(PROGRESS_MAX - (rest * rest * rest) / 1000000U);
}

uint16_t easeInOutCubic(uint16_t p)
{
    p = clampProgress(p);
    if (p < PROGRESS_MAX / 2)
    {
        const uint64_t x = p;
        return static_cast<uint16_t>((4U * x * x * x) / 1000000U);
    }
    const uint64_t q = 2U * (PROGRESS_MAX - p);
    return static_cast<uint16_t>(PROGRESS_MAX - (q * q * q) / 2000000U);
}

int32_t lerp(int32_t from, int32_t to, uint16_t p)
{
    return from + ((to - from) * static_cast<int32_t>(clampProgress(p))) / static_cast<int32_t>(PROGRESS_MAX);
}

bool isFinished(uint16_t tick)
{
    return tick >= END_TICK;
}
} // namespace SplashTimeline
