/*
 * calcdata_graph_types.h
 *
 *  Created on: Dec 19, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_TYPES_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_TYPES_H_

#include "versioned_calcdata.h"

// Input nodes use their relation source index. Each table publishes all its variants together.
typedef enum {
  CALCDATA_NODE_TABLE_FIRST = CALCDATA_RELATION_INPUT_SOURCE_MAX,
  CALCDATA_NODE_RUNUP = CALCDATA_NODE_TABLE_FIRST + CALCDATA_OUTPUT_MAX,
  CALCDATA_NODE_STEPPER,
  CALCDATA_NODE_ETC,
  CALCDATA_NODE_TPS,
  CALCDATA_NODE_IGNITION,
  CALCDATA_NODE_INJECTION,
  CALCDATA_NODE_KNOCKWINDOW,
  CALCDATA_NODE_MAX
}ecu_core_calcdata_node_t;

#define CALCDATA_NODE_TABLE(output) (CALCDATA_NODE_TABLE_FIRST + (output))

typedef struct {
    uint8_t node;
    uint8_t source;
}ecu_core_calcdata_dependency_t;

_Static_assert(CALCDATA_NODE_MAX <= UINT8_MAX, "CalcData node index overflow");

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_GRAPH_TYPES_H_ */
