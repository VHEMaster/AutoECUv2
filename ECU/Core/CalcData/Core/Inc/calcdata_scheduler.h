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
#define CALCDATA_HISTORY_MAX 32

typedef struct {
    ecu_core_calcdata_binding_t source;
    ecu_core_runtime_value_ctx_t value;
}ecu_core_calcdata_history_t;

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
    ecu_core_calcdata_registry_t registry;
    ecu_core_calcdata_execution_plan_t plan;
    ecu_core_calcdata_execution_item_t items[CALCDATA_STEPS_MAX];
    ecu_core_calcdata_binding_t inputs[CALCDATA_INPUTS_MAX];
    ecu_core_calcdata_binding_t outputs[CALCDATA_OUTPUTS_MAX];
    ecu_core_calcdata_history_t history[CALCDATA_HISTORY_MAX];
    uint32_t edges_count;
    uint32_t history_count;
    ecu_config_parameter_id_t virtual_outputs[CALCDATA_OUTPUTS_MAX];
    uint32_t virtual_count;
    ecu_core_calcdata_diagnostic_t diagnostic;
}ecu_core_calcdata_scheduler_t;

struct ecu_core_calcdata_builder_tag {
    const ecu_core_ctx_t *ctx;
    ecu_core_calcdata_scheduler_t *scheduler;
    ecu_core_calcdata_instance_t *instance;
    bool disabled;
    bool virtual_outputs;
};

error_t calcdata_builder_input(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_dependency_t *input);
error_t calcdata_builder_output(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_parameter_ref_t *output);
error_t calcdata_scheduler_build(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler,
    const ecu_core_calcdata_node_t * const *roots, uint32_t count);
void calcdata_scheduler_execute(ecu_core_ctx_t *ctx, const ecu_core_calcdata_execution_plan_t *plan);
void calcdata_scheduler_commit(ecu_core_calcdata_scheduler_t *scheduler);

STATIC_INLINE const ecu_core_runtime_value_ctx_t *calcdata_step_publish(ecu_core_ctx_t *ctx,
    const ecu_core_calcdata_instance_t *instance, uint32_t index, ecu_core_runtime_value_ctx_t value)
{
  ecu_config_parameter_id_t id = instance->outputs[index].id;

  return calcdata_virtual_publish(ctx, id.bitfield.type, id.bitfield.instance, id.bitfield.parameter, &value);
}

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_SCHEDULER_H_ */
