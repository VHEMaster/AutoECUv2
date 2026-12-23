/*
 * calcdata_ignition.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_IGNITION_INC_CALCDATA_IGNITION_H_
#define CORE_CALCDATA_IGNITION_INC_CALCDATA_IGNITION_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_IGNITION_CHILD_STARTUP = 0,
  CALCDATA_IGNITION_CHILD_RUNNING,
  CALCDATA_IGNITION_CHILD_TRANSITION,
  CALCDATA_IGNITION_CHILD_PID,
  CALCDATA_IGNITION_CHILD_IDLE,
  CALCDATA_IGNITION_CHILD_FINAL,
  CALCDATA_IGNITION_CHILD_WRITE,

  CALCDATA_IGNITION_CHILD_MAX
}ecu_core_calcdata_ignition_child_t;

error_t calcdata_ignition_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_IGNITION_INC_CALCDATA_IGNITION_H_ */
