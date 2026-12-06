#include <gui/common/FrontendApplication.hpp>
#include <gui/common/FrontendHeap.hpp>
#include <touchgfx/transitions/NoTransition.hpp>

FrontendApplication::FrontendApplication(Model& m, FrontendHeap& heap)
    : FrontendApplicationBase(m, heap),
      dashboardTransitionCallback()
{
}

void FrontendApplication::gotoDashboardScreenNoTransition()
{
    dashboardTransitionCallback = touchgfx::Callback<FrontendApplication>(this, &FrontendApplication::gotoDashboardScreenNoTransitionImpl);
    pendingScreenTransitionCallback = &dashboardTransitionCallback;
}

void FrontendApplication::gotoDashboardScreenNoTransitionImpl()
{
    touchgfx::makeTransition<DashboardView, DashboardPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}
