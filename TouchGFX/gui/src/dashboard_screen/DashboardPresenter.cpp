#include <gui/dashboard_screen/DashboardView.hpp>
#include <gui/dashboard_screen/DashboardPresenter.hpp>

DashboardPresenter::DashboardPresenter(DashboardView& v)
    : view(v)
{
}

void DashboardPresenter::activate()
{
    view.showData(model->getDashboardData());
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
