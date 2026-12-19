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

typedef struct {
    uint8_t nodes[CALCDATA_NODE_MAX];
    uint8_t count;
    uint8_t cycle_length;
    uint8_t failed_node;
    uint8_t history_sources[CALCDATA_RELATION_INPUT_SOURCE_MAX];
    uint8_t history_count;
}ecu_core_calcdata_plan_t;

error_t core_calcdata_graph_build(const ecu_config_calcdata_t *config, ecu_core_calcdata_plan_t *plan);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_H_ */
