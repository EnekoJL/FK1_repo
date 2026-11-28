#ifndef DASHBOARDVIEW_HPP
#define DASHBOARDVIEW_HPP

#include <gui_generated/dashboard_screen/DashboardViewBase.hpp>
#include <gui/dashboard_screen/DashboardPresenter.hpp>
#include <touchgfx/containers/SwipeContainer.hpp>
#include <gui/containers/HeaderBar.hpp>
#include <gui/containers/RidePage.hpp>
#include <gui/containers/BatteryPage.hpp>
#include <gui/containers/PowertrainPage.hpp>
#include <gui/containers/SystemPage.hpp>
#include <gui/containers/StatsPage.hpp>

/**
 * The only screen: a fixed HeaderBar on top and a SwipeContainer with the
 * pages RIDE, BATTERY, POWERTRAIN, SYSTEM and MAX (extremes since power-on).
 * Only the visible page is updated.
 * Page change: Aux button PG14 short press (Model -> goNextPage(), wraps),
 * the keys 'd' / 'a' in the simulator, or swipe.
 */
class DashboardView : public DashboardViewBase
{
public:
    DashboardView();
    virtual ~DashboardView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleTickEvent();
    virtual void handleKeyEvent(uint8_t key);

    void showData(const DashboardData_t& data);
    void goNextPage();
    void goPreviousPage();

protected:
    enum Page
    {
        PAGE_RIDE = 0,
        PAGE_BATTERY = 1,
        PAGE_POWERTRAIN = 2,
        PAGE_SYSTEM = 3,
        PAGE_STATS = 4
    };

    /** CanvasWidgetRenderer buffer (Designer only adds one for screens with
     *  Designer canvas widgets; ours are created in code). */
    static const uint32_t CANVAS_BUFFER_SIZE = 16000;
    uint8_t canvasBuffer[CANVAS_BUFFER_SIZE];

    HeaderBar header;
    touchgfx::SwipeContainer pages;
    RidePage ridePage;
    BatteryPage batteryPage;
    PowertrainPage powertrainPage;
    SystemPage systemPage;
    StatsPage statsPage;
    uint8_t shownPage;

    void updateVisiblePage(const DashboardData_t& data);
};

#endif // DASHBOARDVIEW_HPP
