/*
 * calcdata_scheduler.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_SCHEDULER_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_SCHEDULER_H_

#include "calcdata_node.h"
#include "calcdata_virtual.h"

#define CALCDATA_INPUTS_MAX 1024
#define CALCDATA_OUTPUTS_MAX 384
#define CALCDATA_PREVIOUS_MAX 32

typedef struct {
    ecu_core_calcdata_binding_t source;
    ecu_core_runtime_value_ctx_t value;
}ecu_core_calcdata_previous_t;

typedef struct {
    error_t error;
    ecu_core_calcdata_location_t location;
    ecu_core_calcdata_location_t other;
    uint32_t input;
    ecu_config_parameter_id_t parameter;
    uint32_t required;
    uint32_t capacity;
    uint32_t cycle_count;
    ecu_core_calcdata_location_t cycle[CALCDATA_STEPS_MAX + 1];
    ecu_config_parameter_id_t keys[CALCDATA_STEPS_MAX];
}ecu_core_calcdata_diagnostic_t;

typedef struct {
    uint16_t owner[CALCDATA_OUTPUTS_MAX];
    uint16_t sorted[CALCDATA_OUTPUTS_MAX];
}ecu_core_calcdata_output_index_t;

typedef struct {
    ecu_core_calcdata_registry_t registry;
    ecu_core_calcdata_execution_plan_t plan;
    union {
        ecu_core_calcdata_output_index_t output_index;
        ecu_core_calcdata_execution_item_t items[CALCDATA_STEPS_MAX];
    };
    ecu_core_calcdata_binding_t inputs[CALCDATA_INPUTS_MAX];
    ecu_core_calcdata_binding_t outputs[CALCDATA_OUTPUTS_MAX];
    ecu_core_calcdata_previous_t previous[CALCDATA_PREVIOUS_MAX];
    uint32_t edges_count;
    uint32_t previous_count;
    ecu_core_calcdata_diagnostic_t diagnostic;
}ecu_core_calcdata_scheduler_t;

typedef struct ecu_core_calcdata_builder_tag {
    const ecu_core_ctx_t *ctx;
    ecu_core_calcdata_scheduler_t *scheduler;
    ecu_core_calcdata_instance_t *instance;
}ecu_core_calcdata_builder_t;

error_t calcdata_builder_input(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_dependency_t *input);
error_t calcdata_builder_output(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_parameter_ref_t *output);
error_t calcdata_scheduler_build(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler);
void calcdata_scheduler_execute(ecu_core_ctx_t *ctx, const ecu_core_calcdata_execution_plan_t *plan);
void calcdata_scheduler_commit(ecu_core_calcdata_scheduler_t *scheduler);

STATIC_INLINE void calcdata_step_publish(ecu_core_ctx_t *ctx,
    const ecu_core_calcdata_instance_t *instance, uint32_t index, ecu_core_runtime_value_ctx_t value)
{
  ecu_config_parameter_id_t id = instance->outputs[index].id;

  calcdata_virtual_publish(ctx, id.bitfield.type, id.bitfield.instance, id.bitfield.parameter, &value);
}

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_SCHEDULER_H_ */
