/*
 * calcdata_etc.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "ETC/calcdata_etc.h"
#include "ETC/calcdata_etc_base.h"
#include "ETC/calcdata_etc_pid_rpm.h"
#include "ETC/calcdata_etc_pid_maf.h"
#include "ETC/calcdata_etc_total.h"
#include "ETC/calcdata_etc_position.h"
#include "ETC/calcdata_etc_write.h"
#include "ETC/calcdata_etc_influence.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_ETC_CHILD_BASE] = calcdata_etc_base_get_node,
    [CALCDATA_ETC_CHILD_PID_RPM] = calcdata_etc_pid_rpm_get_node,
    [CALCDATA_ETC_CHILD_PID_MAF] = calcdata_etc_pid_maf_get_node,
    [CALCDATA_ETC_CHILD_TOTAL] = calcdata_etc_total_get_node,
    [CALCDATA_ETC_CHILD_POSITION] = calcdata_etc_position_get_node,
    [CALCDATA_ETC_CHILD_WRITE] = calcdata_etc_write_get_node,
    [CALCDATA_ETC_CHILD_INFLUENCE] = calcdata_etc_influence_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_ETC,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_etc_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
