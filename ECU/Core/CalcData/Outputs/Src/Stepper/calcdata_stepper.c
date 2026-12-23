/*
 * calcdata_stepper.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Stepper/calcdata_stepper.h"
#include "Stepper/calcdata_stepper_base.h"
#include "Stepper/calcdata_stepper_pid_rpm.h"
#include "Stepper/calcdata_stepper_pid_maf.h"
#include "Stepper/calcdata_stepper_total.h"
#include "Stepper/calcdata_stepper_position.h"
#include "Stepper/calcdata_stepper_write.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_STEPPER_CHILD_BASE] = calcdata_stepper_base_get_node,
    [CALCDATA_STEPPER_CHILD_PID_RPM] = calcdata_stepper_pid_rpm_get_node,
    [CALCDATA_STEPPER_CHILD_PID_MAF] = calcdata_stepper_pid_maf_get_node,
    [CALCDATA_STEPPER_CHILD_TOTAL] = calcdata_stepper_total_get_node,
    [CALCDATA_STEPPER_CHILD_POSITION] = calcdata_stepper_position_get_node,
    [CALCDATA_STEPPER_CHILD_WRITE] = calcdata_stepper_write_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_STEPPER,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_stepper_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
