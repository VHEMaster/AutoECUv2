/*
 * calcdata_sensor_binding.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSOR_BINDING_H_
#define CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSOR_BINDING_H_

#include "calcdata_scheduler.h"

typedef struct {
    ecu_core_calcdata_io_role_t role;
    ecu_config_io_instance_t slot;
    uint32_t parameter;
    uint32_t trusted;
}ecu_core_calcdata_sensor_binding_t;

typedef enum {
  CALCDATA_SENSOR_INPUT_VALUE = 0,
  CALCDATA_SENSOR_INPUT_TRUSTED,

  CALCDATA_SENSOR_INPUT_MAX
}ecu_core_calcdata_sensor_input_t;

error_t calcdata_sensor_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);

STATIC_INLINE ecu_core_runtime_value_ctx_t calcdata_sensor_value(const ecu_core_calcdata_instance_t *step, uint32_t index)
{
  ecu_core_runtime_value_ctx_t value = {0};
  const ecu_core_runtime_value_ctx_t *trusted;

  if(index + CALCDATA_SENSOR_INPUT_TRUSTED < step->inputs_count) {
    value = *step->inputs[index + CALCDATA_SENSOR_INPUT_VALUE].value;
    trusted = step->inputs[index + CALCDATA_SENSOR_INPUT_TRUSTED].value;
    value.valid &= trusted->valid && trusted->value == ECU_RUNTIME_PARAMETER_TRUE;
  }
  return value;
}

#endif /* CORE_CALCDATA_SENSORS_INC_CALCDATA_SENSOR_BINDING_H_ */
