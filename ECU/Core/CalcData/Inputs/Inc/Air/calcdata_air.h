/*
 * calcdata_air.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_AIR_INC_CALCDATA_AIR_H_
#define CORE_CALCDATA_AIR_INC_CALCDATA_AIR_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_AIR_CHILD_ALPHA = 0,
  CALCDATA_AIR_CHILD_MANIFOLD,
  CALCDATA_AIR_CHILD_MODEL,
  CALCDATA_AIR_CHILD_CHARGE,
  CALCDATA_AIR_CHILD_BANK_MAF,
  CALCDATA_AIR_CHILD_TOTAL_MAF,

  CALCDATA_AIR_CHILD_MAX
}ecu_core_calcdata_air_child_t;

error_t calcdata_air_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_AIR_INC_CALCDATA_AIR_H_ */
