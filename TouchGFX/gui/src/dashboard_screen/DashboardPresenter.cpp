#include <gui/dashboard_screen/DashboardView.hpp>
#include <gui/dashboard_screen/DashboardPresenter.hpp>
#include <gui/common/FrontendApplication.hpp>

DashboardPresenter::DashboardPresenter(DashboardView& v)
    : view(v)
{
}

void DashboardPresenter::activate()
{
    if (model->hasData())   // after a theme change; at boot the first snapshot comes with the next tick
    {
        view.showData(model->getDashboardData());
    }
}

void DashboardPresenter::deactivate()
{
}

void DashboardPresenter::dashboardDataChanged(const DashboardData_t& data)
{
    view.showData(data);
}

void DashboardPresenter::nextScreenRequested()
{
    view.goNextPage();
}

void DashboardPresenter::previousScreenRequested()
{
    view.goPreviousPage();
}

const DashboardData_t& DashboardPresenter::getDashboardData() const
{
    return model->getDashboardData();
}

void DashboardPresenter::requestNextScreen()
{
    model->goNextScreen();
}

void DashboardPresenter::requestPreviousScreen()
{
    model->goPreviousScreen();
}

void DashboardPresenter::requestToggleTheme()
{
    model->toggleTheme();
    // Same screen again: every widget is created with the new theme's colours.
    static_cast<FrontendApplication*>(touchgfx::Application::getInstance())->gotoDashboardScreenNoTransition();
}

uint8_t DashboardPresenter::getSavedPage() const
{
    return model->getPage();
}

void DashboardPresenter::savePage(uint8_t page)
{
    model->setPage(page);
}
