/*
 * calcdata_stepper.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_H_
#define CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_STEPPER_CHILD_BASE = 0,
  CALCDATA_STEPPER_CHILD_PID_RPM,
  CALCDATA_STEPPER_CHILD_PID_MAF,
  CALCDATA_STEPPER_CHILD_TOTAL,
  CALCDATA_STEPPER_CHILD_POSITION,
  CALCDATA_STEPPER_CHILD_WRITE,

  CALCDATA_STEPPER_CHILD_MAX
}ecu_core_calcdata_stepper_child_t;

error_t calcdata_stepper_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_H_ */
