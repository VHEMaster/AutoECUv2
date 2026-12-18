/*
 * common.h
 *
 *  Created on: Jun 8, 2024
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_COMMON_H_
#define COMMON_INC_COMMON_H_

#include "main.h"
#include "bool.h"
#include "compiler.h"
#include "ecu_types.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <limits.h>

#include "errors.h"

typedef uint32_t ecu_calibration_instance_t;
typedef uint32_t ecu_runtime_param_index_t;

#define ECU_RUNTIME_PARAMETER_TRUE    (1.0f)
#define ECU_RUNTIME_PARAMETER_FALSE   (0.0f)

typedef struct {
    float value;
    bool valid;
}ecu_core_runtime_value_ctx_t;

STATIC_INLINE bool ecu_value_equals(const ecu_core_runtime_value_ctx_t *val1, const ecu_core_runtime_value_ctx_t *val2)
{
  return val1->valid == val2->valid && val1->value == val2->value;
}

STATIC_INLINE float ecu_get_value_safe(const ecu_core_runtime_value_ctx_t *val, float safevalue)
{
  return val->valid ? val->value : safevalue;
}

#endif /* COMMON_INC_COMMON_H_ */
