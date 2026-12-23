/*
 * calcdata_engine_idle.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle.h"
#include "EngineState/calcdata_engine_state.h"
#include "EngineState/calcdata_engine_idle_deviation.h"
#include "EngineState/calcdata_engine_idle_position.h"
#include "EngineState/calcdata_engine_idle_rpm.h"
#include "EngineState/calcdata_engine_idle_flags.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_ENGINE_IDLE_CHILD_DEVIATION] = calcdata_engine_idle_deviation_get_node,
    [CALCDATA_ENGINE_IDLE_CHILD_POSITION] = calcdata_engine_idle_position_get_node,
    [CALCDATA_ENGINE_IDLE_CHILD_RPM] = calcdata_engine_idle_rpm_get_node,
    [CALCDATA_ENGINE_IDLE_CHILD_FLAGS] = calcdata_engine_idle_flags_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_STATE_CHILD_IDLE,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_engine_idle_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
