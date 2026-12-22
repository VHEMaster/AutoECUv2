/*
 * calcdata_tables.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_

#include "calcdata_scheduler.h"

extern const ecu_config_calcdata_table_t ecu_calcdata_default_tables[CALCDATA_TABLE_MAX];
extern const ecu_core_calcdata_node_t calcdata_node_tables;

void calcdata_tables_reset(const ecu_config_calcdata_table_t *tables);
void calcdata_tables_begin(void);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_TABLES_H_ */
