/*
 * calcdata_engine_state.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_STATE_H_
#define CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_STATE_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_ENGINE_STATE_CHILD_ROTATION = 0,
  CALCDATA_ENGINE_STATE_CHILD_RUNNING_TIME,
  CALCDATA_ENGINE_STATE_CHILD_IDLE,
  CALCDATA_ENGINE_STATE_CHILD_POWERMODING,

  CALCDATA_ENGINE_STATE_CHILD_MAX
}ecu_core_calcdata_engine_state_child_t;

error_t calcdata_engine_state_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_STATE_H_ */
