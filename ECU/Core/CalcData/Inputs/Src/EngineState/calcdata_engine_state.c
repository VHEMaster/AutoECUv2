/*
 * calcdata_engine_state.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_state.h"
#include "EngineState/calcdata_engine_rotation.h"
#include "EngineState/calcdata_engine_running_time.h"
#include "EngineState/calcdata_engine_idle.h"
#include "EngineState/calcdata_engine_powermoding.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_ENGINE_STATE_CHILD_ROTATION] = calcdata_engine_rotation_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_RUNNING_TIME] = calcdata_engine_running_time_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_IDLE] = calcdata_engine_idle_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_POWERMODING] = calcdata_engine_powermoding_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_ENGINE_STATE,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_engine_state_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
