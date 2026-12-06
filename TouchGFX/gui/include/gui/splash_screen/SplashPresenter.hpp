#ifndef SPLASHPRESENTER_HPP
#define SPLASHPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class SplashView;

/**
 * Boot animation presenter. Model events are ignored on purpose (the
 * ModelListener defaults are no-ops): the splash always plays in full, an
 * Aux press does nothing, and the data the Model reads meanwhile is shown by
 * the dashboard as soon as it opens.
 */
class SplashPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    SplashPresenter(SplashView& v);

    virtual void activate();
    virtual void deactivate();

    virtual ~SplashPresenter() {}

    /** View -> application: the animation is over, open the dashboard. */
    void splashFinished();

private:
    SplashPresenter();

    SplashView& view;
};

#endif // SPLASHPRESENTER_HPP
