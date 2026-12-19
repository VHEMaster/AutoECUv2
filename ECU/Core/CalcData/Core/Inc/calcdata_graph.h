/*
 * calcdata_graph.h
 *
 *  Created on: Dec 19, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_H_

#include "calcdata.h"
#include "calcdata_graph_types.h"

error_t core_calcdata_graph_build(const ecu_config_calcdata_t *config, ecu_core_calcdata_plan_t *plan);
error_t core_calcdata_plan_configure(ecu_core_ctx_t *ctx);
void core_calcdata_history_commit(ecu_core_ctx_t *ctx);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_H_ */
