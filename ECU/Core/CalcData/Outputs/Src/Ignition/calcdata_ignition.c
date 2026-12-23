/*
 * calcdata_ignition.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition.h"
#include "Ignition/calcdata_ignition_startup.h"
#include "Ignition/calcdata_ignition_running.h"
#include "Ignition/calcdata_ignition_transition.h"
#include "Ignition/calcdata_ignition_pid.h"
#include "Ignition/calcdata_ignition_idle.h"
#include "Ignition/calcdata_ignition_final.h"
#include "Ignition/calcdata_ignition_write.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_IGNITION_CHILD_STARTUP] = calcdata_ignition_startup_get_node,
    [CALCDATA_IGNITION_CHILD_RUNNING] = calcdata_ignition_running_get_node,
    [CALCDATA_IGNITION_CHILD_TRANSITION] = calcdata_ignition_transition_get_node,
    [CALCDATA_IGNITION_CHILD_PID] = calcdata_ignition_pid_get_node,
    [CALCDATA_IGNITION_CHILD_IDLE] = calcdata_ignition_idle_get_node,
    [CALCDATA_IGNITION_CHILD_FINAL] = calcdata_ignition_final_get_node,
    [CALCDATA_IGNITION_CHILD_WRITE] = calcdata_ignition_write_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_IGNITION,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_ignition_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
