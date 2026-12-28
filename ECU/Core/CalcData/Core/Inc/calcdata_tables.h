/*
 * calcdata_tables.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_

#include "calcdata_scheduler.h"

error_t calcdata_tables_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_tables_reset(const ecu_config_engine_calibration_t *cal, uint32_t banks_count);
uint32_t calcdata_tables_axes_count(void);
void calcdata_tables_begin(void);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_ */
