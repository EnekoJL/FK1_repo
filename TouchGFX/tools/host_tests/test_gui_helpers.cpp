/**
 * Host tests of the pure GUI helpers (no TouchGFX, no board):
 * DashboardFormat, DashboardAlerts, DashboardStyle themes, SplashTimeline.
 * Run: TouchGFX/tools/gui_host_tests.sh
 */
#include <gui/common/DashboardAlerts.hpp>
#include <gui/common/DashboardFormat.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <gui/common/SplashTimeline.hpp>
#include <gui/model/DashboardLimits.hpp>
#include <stdio.h>
#include <string.h>

using namespace DashboardStyle;
using DashboardFormat::DateTime_t;

static int s_failures = 0;
static int s_checks = 0;

#define CHECK(cond)                                                       \
    do                                                                    \
    {                                                                     \
        s_checks++;                                                       \
        if (!(cond))                                                      \
        {                                                                 \
            s_failures++;                                                 \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                 \
    } while (0)

#define CHECK_STR(actual, expected)                                       \
    do                                                                    \
    {                                                                     \
        s_checks++;                                                       \
        if (strcmp((actual), (expected)) != 0)                            \
        {                                                                 \
            s_failures++;                                                 \
            printf("FAIL %s:%d: \"%s\" != \"%s\"\n", __FILE__, __LINE__,  \
                   (actual), (expected));                                 \
        }                                                                 \
    } while (0)

/* All fresh, everything in the normal range, BMS_OK closed. */
static DashboardData_t nominal()
{
    DashboardData_t d;
    memset(&d, 0, sizeof(d));
    d.fresh.b_bms_data_fresh = true;
    d.fresh.b_powertrain_data_fresh = true;
    d.fresh.b_vehicle_data_fresh = true;
    d.system.b_bms_safety_ok = true;
    d.thermal.i16_max_cell_temp_cC = 3000;
    d.powertrain.i32_motor_temp_cC = 6000;
    d.powertrain.i32_heatsink_temp_cC = 4000;
    d.sensors.ui32_battery_12v_mV = 12700;
    return d;
}

static void test_format()
{
    char out[24];
    DashboardFormat::fixedPoint(out, sizeof(out), 112437, 1000, 1, " V");
    CHECK_STR(out, "112.4 V");
    DashboardFormat::fixedPoint(out, sizeof(out), -1250, 1000, 1, " A");
    CHECK_STR(out, "-1.3 A");
    DashboardFormat::duration(out, sizeof(out), 59, false);
    CHECK_STR(out, "0:59");
    DashboardFormat::duration(out, sizeof(out), 3725, true);
    CHECK_STR(out, "~1:02:05");
    DashboardFormat::fileSize(out, sizeof(out), 1);
    CHECK_STR(out, "1 KB");
    DashboardFormat::fileSize(out, sizeof(out), 5u * 1024u * 1024u + 300u * 1024u);
    CHECK_STR(out, "5.3 MB");

    DateTime_t t = {2024, 12, 31, 23, 30, 0};
    DateTime_t local = DashboardFormat::shiftHours(t, 1);
    CHECK(local.year == 2025 && local.month == 1 && local.day == 1 && local.hour == 0);
    DateTime_t leap = {2024, 3, 1, 0, 0, 0};
    DateTime_t back = DashboardFormat::shiftHours(leap, -1);
    CHECK(back.month == 2 && back.day == 29 && back.hour == 23);
}

static void test_colours()
{
    CHECK(DashboardFormat::rgbForMotorTemp(8949) == RGB_TEXT);
    CHECK(DashboardFormat::rgbForMotorTemp(8950) == RGB_WARNING);
    CHECK(DashboardFormat::rgbForMotorTemp(11049) == RGB_WARNING);
    CHECK(DashboardFormat::rgbForMotorTemp(11050) == RGB_DANGER);
    CHECK(DashboardFormat::rgbForHeatsinkTemp(6049) == RGB_TEXT);
    CHECK(DashboardFormat::rgbForHeatsinkTemp(6050) == RGB_WARNING);
    CHECK(DashboardFormat::rgbForHeatsinkTemp(7950) == RGB_DANGER);
    CHECK(DashboardFormat::rgbForCellTemp(4049) == RGB_TEXT);
    CHECK(DashboardFormat::rgbForCellTemp(4050) == RGB_WARNING);
    CHECK(DashboardFormat::rgbForCellTemp(5450) == RGB_DANGER);
    CHECK(DashboardFormat::rgbFor12v(10001) == RGB_TEXT);
    CHECK(DashboardFormat::rgbFor12v(10000) == RGB_WARNING);
    CHECK(DashboardFormat::rgbFor12v(9000) == RGB_WARNING);
    CHECK(DashboardFormat::rgbFor12v(8999) == RGB_DANGER);
}

static void test_battery_marks()
{
    /* Cell bars: light blue highest, deep blue lowest, accent otherwise; thresholds win */
    CHECK(DashboardFormat::rgbForCellBar(3700, false, false) == RGB_ACCENT);
    CHECK(DashboardFormat::rgbForCellBar(3800, true, false) == RGB_MARK_HIGH);
    CHECK(DashboardFormat::rgbForCellBar(3600, false, true) == RGB_MARK_LOW);
    CHECK(DashboardFormat::rgbForCellBar(3700, true, true) == RGB_ACCENT);    /* all equal */
    CHECK(DashboardFormat::rgbForCellBar(4210, true, false) == RGB_WARNING);  /* over Ucl */
    CHECK(DashboardFormat::rgbForCellBar(2900, false, true) == RGB_WARNING);  /* low warning */
    CHECK(DashboardFormat::rgbForCellBar(4250, true, false) == RGB_DANGER);   /* Uup */

    /* Pack NTCs: hottest / coldest / spread over the valid ones only */
    const int16_t temps[5] = {3100, 3100, 5600, 3200, -27315};
    DashboardFormat::TempExtremes_t e = DashboardFormat::tempExtremes(temps, 5);
    CHECK(e.validCount == 4);
    CHECK(e.hottest == 2);
    CHECK(e.coldest == 0);   /* first one on ties */
    CHECK(e.spread_cC == 2500);

    const int16_t one[3] = {-27315, 4000, -27315};
    e = DashboardFormat::tempExtremes(one, 3);
    CHECK(e.validCount == 1);
    CHECK(e.hottest == 1 && e.coldest == 1);
    CHECK(e.spread_cC == 0);

    const int16_t none[2] = {-27315, -27315};
    e = DashboardFormat::tempExtremes(none, 2);
    CHECK(e.validCount == 0);
    CHECK(e.spread_cC == 0);

    const int16_t negative[3] = {-500, 1000, -1200};
    e = DashboardFormat::tempExtremes(negative, 3);
    CHECK(e.hottest == 1 && e.coldest == 2);
    CHECK(e.spread_cC == 2200);
}

static void test_alerts()
{
    DashboardData_t d = nominal();
    DashboardAlerts::Alert_t a = DashboardAlerts::evaluate(d);
    CHECK(a.id == DashboardAlerts::ALERT_NONE);

    // Amber is not an alert, red is (same limits as the value colours).
    d.thermal.i16_max_cell_temp_cC = 5449;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_NONE);
    d.thermal.i16_max_cell_temp_cC = 5550;
    a = DashboardAlerts::evaluate(d);
    CHECK(a.id == DashboardAlerts::ALERT_BATTERY_HOT);
    CHECK_STR(a.text, "BATTERY HOT 56 °C");

    // Stale data: no temperature alert.
    d.fresh.b_bms_data_fresh = false;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_NONE);
    // Sensor error sentinel: no alert.
    d = nominal();
    d.powertrain.i32_motor_temp_cC = DASHBOARD_TEMP_ERROR_cC;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_NONE);

    d = nominal();
    d.powertrain.i32_motor_temp_cC = 11200;
    a = DashboardAlerts::evaluate(d);
    CHECK(a.id == DashboardAlerts::ALERT_MOTOR_HOT);
    CHECK_STR(a.text, "MOTOR HOT 112 °C");

    d = nominal();
    d.powertrain.i32_heatsink_temp_cC = 8100;
    CHECK_STR(DashboardAlerts::evaluate(d).text, "INVERTER HOT 81 °C");

    d = nominal();
    d.sensors.ui32_battery_12v_mV = 8700;
    CHECK_STR(DashboardAlerts::evaluate(d).text, "12 V LOW 8.7 V");
    d.fresh.b_vehicle_data_fresh = false;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_NONE);

    // BMS_OK open wins, also with stale BMS data; the others count as "+N".
    d = nominal();
    d.system.b_bms_safety_ok = false;
    d.fresh.b_bms_data_fresh = false;
    a = DashboardAlerts::evaluate(d);
    CHECK(a.id == DashboardAlerts::ALERT_BMS_OK_OPEN);
    CHECK_STR(a.text, "BMS OK OPEN");
    d.powertrain.i32_motor_temp_cC = 11200;
    d.sensors.ui32_battery_12v_mV = 8000;
    a = DashboardAlerts::evaluate(d);
    CHECK(a.extraCount == 2);
    CHECK_STR(a.text, "BMS OK OPEN +2");

    // BMS fault bits, only with fresh BMS data.
    d = nominal();
    d.bms.ui32_fault_flags = DASHBOARD_BMS_FAULT_CELL_TEMP;
    CHECK_STR(DashboardAlerts::evaluate(d).text, "BMS TEMP FAULT");
    d.bms.ui32_fault_flags |= DASHBOARD_BMS_FAULT_CELL_VOLTAGE;
    CHECK_STR(DashboardAlerts::evaluate(d).text, "CELL VOLTAGE FAULT +1");
    d.fresh.b_bms_data_fresh = false;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_NONE);
    d = nominal();
    d.bms.ui32_fault_flags = DASHBOARD_BMS_FAULT_SAFETY_OPEN;
    CHECK(DashboardAlerts::evaluate(d).id == DashboardAlerts::ALERT_BMS_OK_OPEN);

    // Longest text fits the buffer.
    d = nominal();
    d.powertrain.i32_heatsink_temp_cC = 12000;
    d.sensors.ui32_battery_12v_mV = 5000;
    a = DashboardAlerts::evaluate(d);
    CHECK_STR(a.text, "INVERTER HOT 120 °C +1");
}

static void test_themes()
{
    static const uint32_t ROLES[] = {RGB_BACKGROUND, RGB_PANEL, RGB_DIVIDER, RGB_TEXT, RGB_LABEL,
                                     RGB_ACCENT, RGB_OK, RGB_REGEN, RGB_WARNING, RGB_DANGER, RGB_STALE,
                                     RGB_TRACK, RGB_ZONE_DIM, RGB_MARK_HIGH, RGB_MARK_LOW, RGB_GROUP_BATTERY, RGB_GROUP_TEMPERATURES,
                                     RGB_GROUP_MOTOR, RGB_GROUP_CURRENTS};
    const unsigned count = sizeof(ROLES) / sizeof(ROLES[0]);

    CHECK(getTheme() == THEME_DARK);   // boots dark
    for (unsigned i = 0; i < count; i++)
    {
        CHECK(themed(ROLES[i]) == ROLES[i]);
    }
    setTheme(THEME_LIGHT);
    for (unsigned i = 0; i < count; i++)
    {
        CHECK(themed(ROLES[i]) != ROLES[i]);   // every role has a light colour
    }
    CHECK(themed(RGB_BACKGROUND) == 0xFFFFFFu);
    CHECK(themed(RGB_ON_FILL) == RGB_ON_FILL);         // same in both themes
    CHECK(themed(RGB_ALERT_BLINK) == RGB_ALERT_BLINK);
    CHECK(color(RGB_TEXT) != color(RGB_BACKGROUND));
    setTheme(THEME_DARK);
    CHECK(themed(RGB_BACKGROUND) == 0x000000u);
}

static void test_splash_timeline()
{
    using namespace SplashTimeline;
    const Span span = {10, 20};
    CHECK(progress(0, span) == 0);
    CHECK(progress(10, span) == 0);
    CHECK(progress(15, span) == 500);
    CHECK(progress(19, span) == 900);
    CHECK(progress(20, span) == 1000);
    CHECK(progress(500, span) == 1000);
    const Span empty = {30, 30};   /* degenerate: a step at 30 */
    CHECK(progress(29, empty) == 0);
    CHECK(progress(30, empty) == 1000);

    CHECK(easeOutCubic(0) == 0);
    CHECK(easeOutCubic(1000) == 1000);
    CHECK(easeOutCubic(500) == 875);
    CHECK(easeOutCubic(2000) == 1000);   /* clamped */
    CHECK(easeInOutCubic(0) == 0);
    CHECK(easeInOutCubic(250) == 62);
    CHECK(easeInOutCubic(500) == 500);
    CHECK(easeInOutCubic(750) == 938);   /* 1000 - 62 */
    CHECK(easeInOutCubic(1000) == 1000);
    CHECK(easeInOutCubic(5000) == 1000);  /* clamped */
    uint16_t last = 0;
    bool monotonic = true;
    for (uint16_t p = 0; p <= 1000; p++)
    {
        const uint16_t a = easeInOutCubic(p);
        const uint16_t b = easeOutCubic(p);
        monotonic = monotonic && (a >= last) && (a <= 1000) && (b <= 1000);
        last = a;
    }
    CHECK(monotonic);

    CHECK(lerp(0, 360, 0) == 0);
    CHECK(lerp(0, 360, 500) == 180);
    CHECK(lerp(0, 360, 1000) == 360);
    CHECK(lerp(-160, 520, 500) == 180);
    CHECK(lerp(369, 351, 1000) == 351);   /* title slides up */
    CHECK(lerp(0, 255, 1200) == 255);     /* clamped */

    /* Order of the story and the hand-over at 4.2 s. */
    CHECK(TRACE.endTick < FILL.startTick);
    CHECK(FILL.startTick < TITLE.startTick);
    CHECK(TITLE.startTick < LINE.startTick);
    CHECK(LINE.startTick < SUBTITLE.startTick);
    CHECK(SUBTITLE.endTick < FADE_OUT.startTick);
    CHECK(FADE_OUT.endTick == END_TICK);
    CHECK(END_TICK == (TICKS_PER_SECOND * 42) / 10);
    CHECK(!isFinished(END_TICK - 1));
    CHECK(isFinished(END_TICK));
}

int main()
{
    test_format();
    test_colours();
    test_battery_marks();
    test_alerts();
    test_themes();
    test_splash_timeline();
    printf("%d checks, %d failures\n", s_checks, s_failures);
    return (s_failures == 0) ? 0 : 1;
}
