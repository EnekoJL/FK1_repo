/**
 * @file    DashboardAdapter.hpp
 * @brief   Target only: reads the firmware (Data Broker + safety output +
 *          logger + Aux button events) into DashboardData_t. Never blocks the
 *          GUI task: the Broker is read with try-locks
 *          (b_Broker_TryGet_AllData) and a busy domain keeps its last copy.
 *          Display only (MotoStudent B.10.2.1): nothing is written back.
 */
#ifndef DASHBOARDADAPTER_HPP
#define DASHBOARDADAPTER_HPP

#include <gui/model/DashboardData.hpp>

namespace DashboardAdapter
{
/** Fills @p out from the firmware. Call from the TouchGFX task only. */
void read(DashboardData_t& out);

/** Short presses of the Aux button since boot (wraps). */
uint32_t getNextPageCount();
}

#endif // DASHBOARDADAPTER_HPP
