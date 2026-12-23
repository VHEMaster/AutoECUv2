/*
 * calcdata_sensors.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSORS_H_
#define CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSORS_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_SENSORS_CHILD_ECT = 0,
  CALCDATA_SENSORS_CHILD_IAT,
  CALCDATA_SENSORS_CHILD_MAF,
  CALCDATA_SENSORS_CHILD_BAROMETRIC,

  CALCDATA_SENSORS_CHILD_MAX
}ecu_core_calcdata_sensors_child_t;

error_t calcdata_sensors_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSORS_H_ */
