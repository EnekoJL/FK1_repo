/**
 * @file    AMS_cell_stats.h
 * @brief   Lowest, highest and mean cell voltage of one BMS reading.
 *
 *          Pure domain logic — zero Broker/RTOS/hardware dependency.
 *          AMS_BMS_Task calls it every reading. Any other dispersion figure
 *          is computed afterwards from the 28 voltages in the SD log.
 */
#ifndef ALGORITHMS_CELL_STATS_H_
#define ALGORITHMS_CELL_STATS_H_

#include "AMS_DataStructs.h"
#include <stdint.h>

/**
 * @brief  Min and max (value + first cell index on ties) and rounded mean.
 * @param  p_cell_mV  Cell voltages, mV, index = cell id.
 * @param  ui8_count  Number of cells.
 * @param  p_out      Result. All zero for a NULL array or a zero count.
 *                    Does nothing if p_out is NULL.
 */
void vd_CellStats_Compute(const uint16_t *p_cell_mV,
                          uint8_t ui8_count,
                          AMS_CellVoltageStats_t *p_out);

#endif /* ALGORITHMS_CELL_STATS_H_ */
