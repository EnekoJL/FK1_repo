#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#ifndef SIMULATOR
#include <gui/model/DashboardAdapter.hpp>
#endif
#include <string.h>

Model::Model() : modelListener(0)
#if !DASHBOARD_DEMO_DATA
    , readTicks(0)
#endif
#ifndef SIMULATOR
    , lastPageCount(DashboardAdapter::getNextPageCount())
#endif
{
    // Everything stale until the first snapshot arrives: the GUI shows "---".
    memset(&dashboardData, 0, sizeof(dashboardData));
#if !DASHBOARD_DEMO_DATA
    memset(&firmwareData, 0, sizeof(firmwareData));
#endif
}

void Model::tick()
{
#if DASHBOARD_DEMO_DATA
    demoSource.step();
    setDashboardData(demoSource.getData());
#else
    if (++readTicks >= FIRMWARE_READ_PERIOD_TICKS)
    {
        readTicks = 0;
        DashboardAdapter::read(firmwareData);
        setDashboardData(firmwareData);
    }
#endif
#ifndef SIMULATOR
    pollAuxButton();
#endif
}

#ifndef SIMULATOR
void Model::pollAuxButton()
{
    // One page per short press; several presses between two frames are not lost.
    const uint32_t count = DashboardAdapter::getNextPageCount();
    if (count != lastPageCount)
    {
        lastPageCount++;
        goNextScreen();
    }
}
#endif

void Model::setDashboardData(const DashboardData_t& data)
{
    dashboardData = data;
    peakTracker.update(dashboardData);   // extremes since power-on (MAX page)
    if (modelListener != 0)
    {
        modelListener->dashboardDataChanged(dashboardData);
    }
}

void Model::goNextScreen()
{
    if (modelListener != 0)
    {
        modelListener->nextScreenRequested();
    }
}

void Model::goPreviousScreen()
{
    if (modelListener != 0)
    {
        modelListener->previousScreenRequested();
    }
}
