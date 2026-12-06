#ifndef FRONTENDAPPLICATION_HPP
#define FRONTENDAPPLICATION_HPP

#include <gui_generated/common/FrontendApplicationBase.hpp>

class FrontendHeap;

using namespace touchgfx;

class FrontendApplication : public FrontendApplicationBase
{
public:
    FrontendApplication(Model& m, FrontendHeap& heap);
    virtual ~FrontendApplication() { }

    virtual void handleTickEvent()
    {
        model.tick();
        FrontendApplicationBase::handleTickEvent();
    }

    /**
     * Goes to the dashboard (end of the splash, theme change). Written here
     * because Designer generates a goto only for the start screen (Splash)
     * and for screens that a Designer interaction opens.
     */
    void gotoDashboardScreenNoTransition();

private:
    touchgfx::Callback<FrontendApplication> dashboardTransitionCallback;
    void gotoDashboardScreenNoTransitionImpl();
};

#endif // FRONTENDAPPLICATION_HPP
