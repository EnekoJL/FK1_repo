#ifndef DASHBOARDPRESENTER_HPP
#define DASHBOARDPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class DashboardView;

class DashboardPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    DashboardPresenter(DashboardView& v);

    virtual void activate();
    virtual void deactivate();

    virtual ~DashboardPresenter() {}

    /* Model -> View */
    virtual void dashboardDataChanged(const DashboardData_t& data);
    virtual void nextScreenRequested();
    virtual void previousScreenRequested();

    /* View -> Model */
    const DashboardData_t& getDashboardData() const;
    void requestNextScreen();
    void requestPreviousScreen();
    /** Switches light / dark and rebuilds the screen on the same page. */
    void requestToggleTheme();
    uint8_t getSavedPage() const;
    void savePage(uint8_t page);

private:
    DashboardPresenter();

    DashboardView& view;
};

#endif // DASHBOARDPRESENTER_HPP
