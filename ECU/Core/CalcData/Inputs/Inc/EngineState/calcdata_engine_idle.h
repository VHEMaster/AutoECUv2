/*
 * calcdata_engine_idle.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_IDLE_H_
#define CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_IDLE_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_ENGINE_IDLE_CHILD_DEVIATION = 0,
  CALCDATA_ENGINE_IDLE_CHILD_POSITION,
  CALCDATA_ENGINE_IDLE_CHILD_RPM,
  CALCDATA_ENGINE_IDLE_CHILD_FLAGS,

  CALCDATA_ENGINE_IDLE_CHILD_MAX
}ecu_core_calcdata_engine_idle_child_t;

error_t calcdata_engine_idle_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_IDLE_H_ */
