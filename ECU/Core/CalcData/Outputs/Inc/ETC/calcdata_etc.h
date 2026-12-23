/*
 * calcdata_etc.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_ETC_INC_CALCDATA_ETC_H_
#define CORE_CALCDATA_ETC_INC_CALCDATA_ETC_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_ETC_CHILD_BASE = 0,
  CALCDATA_ETC_CHILD_PID_RPM,
  CALCDATA_ETC_CHILD_PID_MAF,
  CALCDATA_ETC_CHILD_TOTAL,
  CALCDATA_ETC_CHILD_POSITION,
  CALCDATA_ETC_CHILD_WRITE,
  CALCDATA_ETC_CHILD_INFLUENCE,

  CALCDATA_ETC_CHILD_MAX
}ecu_core_calcdata_etc_child_t;

error_t calcdata_etc_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_ETC_INC_CALCDATA_ETC_H_ */
