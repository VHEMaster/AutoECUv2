/*
 * calcdata_injection.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_INJECTION_INC_CALCDATA_INJECTION_H_
#define CORE_CALCDATA_INJECTION_INC_CALCDATA_INJECTION_H_

#include "calcdata_node.h"

typedef enum {
  CALCDATA_INJECTION_CHILD_COUNTER = 0,
  CALCDATA_INJECTION_CHILD_STARTUP,
  CALCDATA_INJECTION_CHILD_BASE,
  CALCDATA_INJECTION_CHILD_CORRECTIONS,
  CALCDATA_INJECTION_CHILD_MASS,
  CALCDATA_INJECTION_CHILD_PHASE,
  CALCDATA_INJECTION_CHILD_CY,
  CALCDATA_INJECTION_CHILD_WRITE,

  CALCDATA_INJECTION_CHILD_MAX
}ecu_core_calcdata_injection_child_t;

STATIC_INLINE float calcdata_injection_fuel_factor(const ecu_core_runtime_value_ctx_t *fuel_trim,
    const ecu_core_runtime_value_ctx_t *lambda_trim)
{
  float fuel = ecu_get_value_safe(fuel_trim, 0.0f);
  float lambda = ecu_get_value_safe(lambda_trim, 0.0f);

  return MAX(0.0f, 1.0f + fuel) * MAX(0.0f, 1.0f + lambda);
}

error_t calcdata_injection_get_node(const ecu_core_calcdata_node_t **node);

#endif /* CORE_CALCDATA_INJECTION_INC_CALCDATA_INJECTION_H_ */
