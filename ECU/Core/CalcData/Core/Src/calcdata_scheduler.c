/*
 * calcdata_scheduler.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_scheduler.h"
#include "config_global.h"

typedef struct {
    uint32_t inputs;
    uint32_t outputs;
    uint16_t owner[CALCDATA_OUTPUTS_MAX];
    uint16_t sorted[CALCDATA_OUTPUTS_MAX];
    uint16_t producer[CALCDATA_INPUTS_MAX];
    uint16_t degree[CALCDATA_STEPS_MAX];
    bool unavailable[CALCDATA_STEPS_MAX];
}ecu_core_calcdata_workspace_t;

// Configuration runs exclusively while the slow loop is stopped.
static BSS_SECTION ecu_core_calcdata_workspace_t workspace;

static error_t calcdata_capacity(ecu_core_calcdata_scheduler_t *scheduler, uint32_t used, uint32_t limit)
{
  if(used >= limit) {
    scheduler->diagnostic.required = used + 1;
    scheduler->diagnostic.capacity = limit;
    return E_OVERFLOW;
  }
  return E_OK;
}

static error_t calcdata_previous(ecu_core_calcdata_scheduler_t *scheduler, ecu_core_calcdata_binding_t *binding)
{
  ecu_core_calcdata_history_t *slot;
  error_t err;

  for(uint32_t i = 0; i < scheduler->history_count; i++) {
    slot = &scheduler->history[i];
    if(slot->source.id.id == binding->id.id) {
      binding->value = &slot->value;
      return E_OK;
    }
  }

  err = calcdata_capacity(scheduler, scheduler->history_count, CALCDATA_HISTORY_MAX);
  RETURN_IF(err != E_OK, err);
  slot = &scheduler->history[scheduler->history_count++];
  slot->source = *binding;
  binding->value = &slot->value;
  return E_OK;
}

error_t calcdata_builder_input(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_dependency_t *input)
{
  ecu_core_calcdata_scheduler_t *scheduler = builder->scheduler;
  ecu_core_calcdata_instance_t *instance = builder->instance;
  ecu_core_calcdata_binding_t *binding;
  error_t err;

  scheduler->diagnostic.input = instance->inputs_count;
  RETURN_IF(input->time >= CALCDATA_DEPENDENCY_MAX, E_PARAM);
  err = calcdata_capacity(scheduler, workspace.inputs, CALCDATA_INPUTS_MAX);
  RETURN_IF(err != E_OK, err);
  binding = &scheduler->inputs[workspace.inputs];
  err = calcdata_resolve(builder->ctx, instance->location.bank, &input->parameter, binding);
  scheduler->diagnostic.parameter = binding->id;
  RETURN_IF(err != E_OK, err);
  if(input->time == CALCDATA_DEPENDENCY_PREVIOUS) {
    err = calcdata_previous(scheduler, binding);
    RETURN_IF(err != E_OK, err);
  }
  workspace.inputs++;
  instance->inputs_count++;
  return E_OK;
}

// Index canonical output keys once. Keep bindings in declaration order for process().
static uint32_t calcdata_output_index(const ecu_core_calcdata_scheduler_t *scheduler, uint32_t key)
{
  uint32_t first = 0;
  uint32_t end = workspace.outputs;

  while(first < end) {
    uint32_t mid = first + (end - first) / 2;
    if(scheduler->outputs[workspace.sorted[mid]].id.id < key) {
      first = mid + 1;
    } else {
      end = mid;
    }
  }
  return first;
}

error_t calcdata_builder_output(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_parameter_ref_t *output)
{
  ecu_core_calcdata_scheduler_t *scheduler = builder->scheduler;
  ecu_core_calcdata_instance_t *instance = builder->instance;
  ecu_core_calcdata_binding_t *binding;
  error_t err;

  err = calcdata_capacity(scheduler, workspace.outputs, CALCDATA_OUTPUTS_MAX);
  RETURN_IF(err != E_OK, err);
  binding = &scheduler->outputs[workspace.outputs];
  err = calcdata_resolve(builder->ctx, instance->location.bank, output, binding);
  scheduler->diagnostic.parameter = binding->id;
  RETURN_IF(err != E_OK, err);
  RETURN_IF((binding->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA) !=
      (binding->id.bitfield.read_write == ECU_COMMON_READ), E_PARAM);
  uint32_t pos = calcdata_output_index(scheduler, binding->id.id);
  if(pos < workspace.outputs && scheduler->outputs[workspace.sorted[pos]].id.id == binding->id.id) {
    scheduler->diagnostic.other = scheduler->registry.instances[workspace.owner[workspace.sorted[pos]]].location;
    return E_EXISTS;
  }
  memmove(&workspace.sorted[pos + 1], &workspace.sorted[pos], (workspace.outputs - pos) * sizeof(workspace.sorted[0]));
  workspace.sorted[pos] = workspace.outputs;
  if(builder->virtual_outputs && builder->disabled) {
    RETURN_IF(binding->id.bitfield.entity != ECU_COMMON_ENTITY_CALCDATA, E_PARAM);
    scheduler->virtual_outputs[scheduler->virtual_count++] = binding->id;
  }
  workspace.owner[workspace.outputs++] = instance - scheduler->registry.instances;
  instance->outputs_count++;
  return E_OK;
}

static error_t calcdata_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  ecu_core_calcdata_instance_t *instance = &scheduler->registry.instances[index];
  const ecu_core_calcdata_step_t *step = instance->step;
  ecu_core_calcdata_builder_t builder = { .ctx = ctx, .scheduler = scheduler, .instance = instance };
  error_t err;

  scheduler->diagnostic.location = instance->location;
  instance->inputs = &scheduler->inputs[workspace.inputs];
  instance->outputs = &scheduler->outputs[workspace.outputs];
  if(step->configure) {
    err = step->configure(ctx, &builder);
    RETURN_IF(err != E_OK, err);
  }

  if(builder.disabled) {
    workspace.unavailable[index] = true;
    RETURN_IF(instance->inputs_count || instance->outputs_count, E_INVALACT);
    RETURN_IF(!builder.virtual_outputs, E_OK);
  } else {
    for(uint32_t i = 0; i < step->dependencies_count; i++) {
      err = calcdata_builder_input(&builder, &step->dependencies[i]);
      RETURN_IF(err != E_OK, err);
    }
  }
  for(uint32_t i = 0; i < step->outputs_count; i++) {
    err = calcdata_builder_output(&builder, &step->outputs[i]);
    RETURN_IF(err != E_OK, err);
  }
  return E_OK;
}

static error_t calcdata_connect(ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  const ecu_core_calcdata_instance_t *instance = &scheduler->registry.instances[index];
  uint32_t offset = instance->inputs - scheduler->inputs;

  for(uint32_t i = 0; i < instance->inputs_count; i++) {
    const ecu_core_calcdata_binding_t *input = &instance->inputs[i];
    uint32_t j;
    uint16_t owner;

    scheduler->diagnostic.location = instance->location;
    scheduler->diagnostic.input = i;
    scheduler->diagnostic.parameter = input->id;
    j = calcdata_output_index(scheduler, input->id.id);
    if(j == workspace.outputs || scheduler->outputs[workspace.sorted[j]].id.id != input->id.id) {
      RETURN_IF(input->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA ||
          input->id.bitfield.read_write == ECU_COMMON_WRITE, E_NOTRDY);
      continue;
    }

    j = workspace.sorted[j];
    owner = workspace.owner[j];
    // A PREVIOUS binding points at the history slot instead of FINAL.
    if(workspace.unavailable[owner] || input->value != scheduler->outputs[j].value) {
      continue;
    }
    for(j = 0; j < i; j++) {
      if(workspace.producer[offset + j] == owner) {
        break;
      }
    }
    if(j == i) {
      workspace.producer[offset + i] = owner;
      workspace.degree[index]++;
      scheduler->edges_count++;
    }
  }
  return E_OK;
}

static bool calcdata_before(const ecu_core_calcdata_location_t *a, const ecu_core_calcdata_location_t *b)
{
  if(a->node != b->node) {
    return a->node < b->node;
  }
  if(a->step != b->step) {
    return a->step < b->step;
  }
  return a->bank < b->bank;
}

static error_t calcdata_cycle(ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  ecu_core_calcdata_diagnostic_t *diag = &scheduler->diagnostic;
  const ecu_core_calcdata_instance_t *instance;
  uint32_t count = 0;
  uint32_t offset;

  // Follow unscheduled predecessors and discard any tail leading into the cycle.
  while(count <= scheduler->registry.count) {
    instance = &scheduler->registry.instances[index];
    diag->cycle[count] = instance->location;
    for(uint32_t i = 0; i < count; i++) {
      if(!calcdata_before(&diag->cycle[i], &instance->location) &&
          !calcdata_before(&instance->location, &diag->cycle[i])) {
        diag->cycle_count = count - i + 1;
        memmove(diag->cycle, &diag->cycle[i], diag->cycle_count * sizeof(diag->cycle[0]));
        memmove(diag->keys, &diag->keys[i], (count - i) * sizeof(diag->keys[0]));
        diag->location = diag->cycle[0];
        diag->parameter = diag->keys[0];
        return E_INVALACT;
      }
    }
    offset = instance->inputs - scheduler->inputs;
    for(uint32_t i = 0; i < instance->inputs_count; i++) {
      uint16_t owner = workspace.producer[offset + i];
      if(owner != UINT16_MAX && !workspace.unavailable[owner]) {
        diag->keys[count] = instance->inputs[i].id;
        index = owner;
        break;
      }
    }
    count++;
  }
  return E_FAULT;
}

static error_t calcdata_sort(ecu_core_calcdata_scheduler_t *scheduler)
{
  const ecu_core_calcdata_registry_t *registry = &scheduler->registry;
  uint32_t count = 0;
  uint32_t ready, pending;

  while(true) {
    ready = pending = registry->count;
    for(uint32_t i = 0; i < registry->count; i++) {
      if(!workspace.unavailable[i]) {
        pending = i;
        if(!workspace.degree[i] && (ready == registry->count ||
            calcdata_before(&registry->instances[i].location, &registry->instances[ready].location))) {
          ready = i;
        }
      }
    }
    if(pending == registry->count) {
      break;
    }
    if(ready == registry->count) {
      return calcdata_cycle(scheduler, pending);
    }

    workspace.unavailable[ready] = true;
    scheduler->items[count].process = registry->instances[ready].step->process;
    scheduler->items[count++].userdata = &registry->instances[ready];
    for(uint32_t i = 0; i < registry->count; i++) {
      const ecu_core_calcdata_instance_t *instance = &registry->instances[i];
      uint32_t offset = instance->inputs - scheduler->inputs;

      for(uint32_t j = 0; j < instance->inputs_count; j++) {
        if(workspace.producer[offset + j] == ready) {
          workspace.degree[i]--;
          break;
        }
      }
    }
  }
  scheduler->plan.items = scheduler->items;
  scheduler->plan.count = count;
  return E_OK;
}

error_t calcdata_scheduler_build(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler,
    const ecu_core_calcdata_node_t * const *roots, uint32_t count)
{
  const ecu_config_engine_calibration_t *cal;
  error_t err = E_OK;

  RETURN_IF(scheduler == NULL, E_PARAM);
  memset(scheduler, 0, sizeof(*scheduler));
  memset(&workspace, 0, sizeof(workspace));
  memset(workspace.producer, 0xFF, sizeof(workspace.producer));

  do {
    BREAK_IF_ACTION(ctx == NULL || ctx->calibration == NULL, err = E_PARAM);
    cal = ctx->calibration;
    BREAK_IF_ACTION(!cal->cylinders.cylinders_count || cal->cylinders.cylinders_count > ECU_CYLINDER_MAX, err = E_PARAM);
    for(uint32_t i = 0; i < cal->cylinders.cylinders_count; i++) {
      BREAK_IF_ACTION(cal->cylinders.cylinders[i].bank >= cal->cylinders.banks_count, err = E_PARAM);
    }
    BREAK_IF(err != E_OK);
    err = calcdata_nodes_register(&scheduler->registry, roots, count, cal->cylinders.banks_count);
    scheduler->diagnostic.location = scheduler->registry.current;
    scheduler->diagnostic.required = scheduler->registry.required;
    scheduler->diagnostic.capacity = scheduler->registry.capacity;
    BREAK_IF(err != E_OK);
    for(uint32_t i = 0; i < scheduler->registry.count; i++) {
      err = calcdata_configure(ctx, scheduler, i);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
    for(uint32_t i = 0; i < scheduler->registry.count; i++) {
      err = calcdata_connect(scheduler, i);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
    err = calcdata_sort(scheduler);
  } while(0);

  if(err == E_OK) {
    memset(&scheduler->diagnostic, 0, sizeof(scheduler->diagnostic));
  }
  scheduler->diagnostic.error = err;
  return err;
}

void calcdata_scheduler_execute(ecu_core_ctx_t *ctx, const ecu_core_calcdata_execution_plan_t *plan)
{
  for(uint32_t i = 0; i < plan->count; i++) {
    const ecu_core_calcdata_execution_item_t *item = &plan->items[i];

    item->process(ctx, item->userdata);
  }
}

void calcdata_scheduler_commit(ecu_core_calcdata_scheduler_t *scheduler)
{
  for(uint32_t i = 0; i < scheduler->history_count; i++) {
    scheduler->history[i].value = *scheduler->history[i].source.value;
  }
}
