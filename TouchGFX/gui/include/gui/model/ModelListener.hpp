#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>

class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    /** A new data snapshot is available. */
    virtual void dashboardDataChanged(const DashboardData_t& data) {}

    /** Page navigation requested (button, key...). */
    virtual void nextScreenRequested() {}
    virtual void previousScreenRequested() {}

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
