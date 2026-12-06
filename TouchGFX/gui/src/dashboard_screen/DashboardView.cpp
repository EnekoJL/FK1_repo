#include <gui/dashboard_screen/DashboardView.hpp>
#include <gui/common/DashboardStyle.hpp>
#include <touchgfx/canvas_widget_renderer/CanvasWidgetRenderer.hpp>

using namespace touchgfx;

namespace
{
const uint16_t SWIPE_CUTOFF_PX = 80;
const uint16_t SWIPE_ELASTIC_PX = 40;
const uint8_t PAGE_ANIMATION_TICKS = 16;
} // namespace

DashboardView::DashboardView()
    : shownPage(PAGE_RIDE), headerTapCallback(this, &DashboardView::onHeaderTap)
{
    CanvasWidgetRenderer::setupBuffer(canvasBuffer, CANVAS_BUFFER_SIZE);
}

void DashboardView::setupScreen()
{
    DashboardViewBase::setupScreen();
    __background.setColor(DashboardStyle::color(DashboardStyle::RGB_BACKGROUND));
    background.setColor(DashboardStyle::color(DashboardStyle::RGB_BACKGROUND));

    header.setup();
    header.setTapAction(headerTapCallback);
    add(header);

    ridePage.setup();
    batteryPage.setup();
    powertrainPage.setup();
    statsPage.setup();
    filesPage.setup();
    pages.setXY(0, DashboardStyle::HEADER_HEIGHT);
    pages.add(ridePage);
    pages.add(batteryPage);
    pages.add(powertrainPage);
    pages.add(statsPage);
    pages.add(filesPage);
    pages.setSwipeCutoff(SWIPE_CUTOFF_PX);
    pages.setEndSwipeElasticWidth(SWIPE_ELASTIC_PX);
    shownPage = presenter->getSavedPage();   // same page after a theme change
    pages.setSelectedPage(shownPage);
    header.setSelectedPage(shownPage);
    add(pages);
}

void DashboardView::onHeaderTap()
{
    presenter->requestToggleTheme();
}

void DashboardView::tearDownScreen()
{
    DashboardViewBase::tearDownScreen();
}

void DashboardView::handleTickEvent()
{
    const uint8_t selected = pages.getSelectedPage();
    if (selected != shownPage)
    {
        // Page changed (swipe or button): show it with the latest data at once.
        shownPage = selected;
        presenter->savePage(selected);
        header.setSelectedPage(selected);
        updateVisiblePage(presenter->getDashboardData());
    }
    header.tick();
    if (shownPage == PAGE_RIDE)
    {
        ridePage.tick();
    }
}

void DashboardView::handleKeyEvent(uint8_t key)
{
    // Simulator keyboard; on the board the Aux button (PG14) calls Model::goNextScreen().
    if (key == 'd' || key == 'D')
    {
        presenter->requestNextScreen();
    }
    else if (key == 'a' || key == 'A')
    {
        presenter->requestPreviousScreen();
    }
    else if (key == 't' || key == 'T')
    {
        presenter->requestToggleTheme();
    }
}

void DashboardView::showData(const DashboardData_t& data)
{
    header.update(data);
    updateVisiblePage(data);
}

void DashboardView::updateVisiblePage(const DashboardData_t& data)
{
    switch (shownPage)
    {
    case PAGE_RIDE:
        ridePage.update(data);
        break;
    case PAGE_BATTERY:
        batteryPage.update(data);
        break;
    case PAGE_POWERTRAIN:
        powertrainPage.update(data);
        break;
    case PAGE_STATS:
        statsPage.update(data);
        break;
    case PAGE_FILES:
    default:
        filesPage.update(data);
        break;
    }
}

void DashboardView::goNextPage()
{
    const uint8_t selected = pages.getSelectedPage();
    if (selected + 1 < pages.getNumberOfPages())
    {
        pages.goNextPage(PAGE_ANIMATION_TICKS);
    }
    else
    {
        pages.goToPage(0, PAGE_ANIMATION_TICKS);  // wrap: one button cycles all pages
    }
}

void DashboardView::goPreviousPage()
{
    const uint8_t selected = pages.getSelectedPage();
    if (selected > 0)
    {
        pages.goPreviousPage(PAGE_ANIMATION_TICKS);
    }
    else
    {
        pages.goToPage(pages.getNumberOfPages() - 1, PAGE_ANIMATION_TICKS);
    }
}
