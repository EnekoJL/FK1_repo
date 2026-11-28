#ifndef MODEL_HPP
#define MODEL_HPP

#include <gui/model/DashboardData.hpp>
#include <gui/model/PeakTracker.hpp>

/** 1 = the GUI feeds itself with DemoDataSource; 0 = it reads the firmware
 *  (DashboardAdapter). Default: demo in the simulator, firmware on the board. */
#ifndef DASHBOARD_DEMO_DATA
#ifdef SIMULATOR
#define DASHBOARD_DEMO_DATA 1
#else
#define DASHBOARD_DEMO_DATA 0
#endif
#endif

#if DASHBOARD_DEMO_DATA
#include <gui/model/DemoDataSource.hpp>
#endif

class ModelListener;

class Model
{
public:
    Model();

    void bind(ModelListener* listener)
    {
        modelListener = listener;
    }

    /**
     * Called by TouchGFX every frame (60 Hz). Feeds the demo data, or reads
     * the firmware every FIRMWARE_READ_PERIOD_TICKS (20 Hz). On the board it
     * also turns Aux button short presses (PG14) into goNextScreen().
     */
    void tick();

    /**
     * The single entry point for the data: a full snapshot (1:1 copy of the
     * Broker fields). The dashboard only displays it (MotoStudent B.10.2.1).
     */
    void setDashboardData(const DashboardData_t& data);

    const DashboardData_t& getDashboardData() const
    {
        return dashboardData;
    }

    /** Page navigation: Aux button on the board, keys in the simulator, swipe. */
    void goNextScreen();
    void goPreviousScreen();

protected:
    ModelListener* modelListener;

private:
    static const uint8_t FIRMWARE_READ_PERIOD_TICKS = 3;  // 60 Hz / 3 = 20 Hz

    DashboardData_t dashboardData;
    PeakTracker peakTracker;
#if DASHBOARD_DEMO_DATA
    DemoDataSource demoSource;
#else
    DashboardData_t firmwareData;
    uint8_t readTicks;
#endif
#ifndef SIMULATOR
    uint32_t lastPageCount;

    void pollAuxButton();
#endif
};

#endif // MODEL_HPP
