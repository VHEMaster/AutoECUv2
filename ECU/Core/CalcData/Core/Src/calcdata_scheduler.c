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
    bool scheduled[CALCDATA_STEPS_MAX];
}ecu_core_calcdata_workspace_t;

// Configuration runs exclusively while the slow loop is stopped.
static BSS_SECTION ecu_core_calcdata_workspace_t workspace;

static error_t calcdata_capacity(ecu_core_calcdata_scheduler_t *scheduler, uint32_t used, uint32_t limit)
{
  error_t err = E_OK;

  do {
    if(used >= limit) {
      scheduler->diagnostic.required = used + 1;
      scheduler->diagnostic.capacity = limit;
      err = E_OVERFLOW;
      break;
    }
  } while(0);

  return err;
}

static error_t calcdata_previous(ecu_core_calcdata_scheduler_t *scheduler, ecu_core_calcdata_binding_t *binding)
{
  ecu_core_calcdata_previous_t *slot;
  error_t err = E_OK;
  uint32_t i;

  do {
    slot = NULL;
    for(i = 0; i < scheduler->previous_count; i++) {
      if(scheduler->previous[i].source.id.id == binding->id.id) {
        slot = &scheduler->previous[i];
        break;
      }
    }
    if(slot != NULL) {
      binding->value = &slot->value;
      break;
    }

    err = calcdata_capacity(scheduler, scheduler->previous_count, CALCDATA_PREVIOUS_MAX);
    BREAK_IF(err != E_OK);
    slot = &scheduler->previous[scheduler->previous_count++];
    slot->value = (ecu_core_runtime_value_ctx_t){0};
    slot->source = *binding;
    binding->value = &slot->value;
  } while(0);

  return err;
}

error_t calcdata_builder_input(ecu_core_calcdata_builder_t *builder, const ecu_core_calcdata_dependency_t *input)
{
  ecu_core_calcdata_scheduler_t *scheduler = builder->scheduler;
  ecu_core_calcdata_instance_t *instance = builder->instance;
  ecu_core_calcdata_binding_t *binding;
  error_t err = E_OK;

  do {
    scheduler->diagnostic.input = instance->inputs_count;
    BREAK_IF_ACTION(input->time >= CALCDATA_DEPENDENCY_MAX, err = E_PARAM);
    err = calcdata_capacity(scheduler, workspace.inputs, CALCDATA_INPUTS_MAX);
    BREAK_IF(err != E_OK);
    binding = &scheduler->inputs[workspace.inputs];
    err = calcdata_resolve(builder->ctx, instance->location.bank, &input->parameter, binding);
    scheduler->diagnostic.parameter = binding->id;
    BREAK_IF(err != E_OK);
    if(input->time == CALCDATA_DEPENDENCY_PREVIOUS) {
      err = calcdata_previous(scheduler, binding);
      BREAK_IF(err != E_OK);
    }
    workspace.inputs++;
    instance->inputs_count++;
  } while(0);

  return err;
}

// Index canonical output keys once. Keep bindings in declaration order for process().
static uint32_t calcdata_output_index(const ecu_core_calcdata_scheduler_t *scheduler, uint32_t key)
{
  uint32_t first = 0;
  uint32_t end = workspace.outputs;
  uint32_t mid;

  while(first < end) {
    mid = first + (end - first) / 2;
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
  error_t err = E_OK;
  uint32_t pos;

  do {
    err = calcdata_capacity(scheduler, workspace.outputs, CALCDATA_OUTPUTS_MAX);
    BREAK_IF(err != E_OK);
    binding = &scheduler->outputs[workspace.outputs];
    err = calcdata_resolve(builder->ctx, instance->location.bank, output, binding);
    scheduler->diagnostic.parameter = binding->id;
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION((binding->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA) !=
        (binding->id.bitfield.read_write == ECU_COMMON_READ), err = E_PARAM);
    pos = calcdata_output_index(scheduler, binding->id.id);
    if(pos < workspace.outputs && scheduler->outputs[workspace.sorted[pos]].id.id == binding->id.id) {
      scheduler->diagnostic.other = scheduler->registry.instances[workspace.owner[workspace.sorted[pos]]].location;
      err = E_EXISTS;
      break;
    }
    memmove(&workspace.sorted[pos + 1], &workspace.sorted[pos], (workspace.outputs - pos) * sizeof(workspace.sorted[0]));
    workspace.sorted[pos] = workspace.outputs;
    workspace.owner[workspace.outputs++] = instance - scheduler->registry.instances;
    instance->outputs_count++;
  } while(0);

  return err;
}

static error_t calcdata_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  ecu_core_calcdata_instance_t *instance = &scheduler->registry.instances[index];
  const ecu_core_calcdata_step_t *step = instance->step;
  ecu_core_calcdata_builder_t builder = {
      .ctx = ctx,
      .scheduler = scheduler,
      .instance = instance
  };
  error_t err = E_OK;
  uint32_t i;

  do {
    scheduler->diagnostic.location = instance->location;
    instance->inputs_count = 0;
    instance->outputs_count = 0;
    instance->inputs = &scheduler->inputs[workspace.inputs];
    instance->outputs = &scheduler->outputs[workspace.outputs];
    if(step->configure) {
      err = step->configure(ctx, &builder);
      BREAK_IF(err != E_OK);
    }

    for(i = 0; i < step->dependencies_count; i++) {
      err = calcdata_builder_input(&builder, &step->dependencies[i]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(i = 0; i < step->outputs_count; i++) {
      err = calcdata_builder_output(&builder, &step->outputs[i]);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static error_t calcdata_connect(ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  const ecu_core_calcdata_instance_t *instance = &scheduler->registry.instances[index];
  uint32_t offset = instance->inputs - scheduler->inputs;
  error_t err = E_OK;
  uint32_t i;
  const ecu_core_calcdata_binding_t *input;
  uint32_t j;
  uint16_t owner;

  do {
    for(i = 0; i < instance->inputs_count; i++) {
      input = &instance->inputs[i];

      scheduler->diagnostic.location = instance->location;
      scheduler->diagnostic.input = i;
      scheduler->diagnostic.parameter = input->id;
      j = calcdata_output_index(scheduler, input->id.id);
      if(j == workspace.outputs || scheduler->outputs[workspace.sorted[j]].id.id != input->id.id) {
        BREAK_IF_ACTION(input->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA ||
            input->id.bitfield.read_write == ECU_COMMON_WRITE, err = E_NOTRDY);
        continue;
      }

      j = workspace.sorted[j];
      owner = workspace.owner[j];
      // A PREVIOUS binding points at the previous slot instead of FINAL.
      if(input->value != scheduler->outputs[j].value) {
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
  } while(0);

  return err;
}

static bool calcdata_before(const ecu_core_calcdata_location_t *a, const ecu_core_calcdata_location_t *b)
{
  if(a->node != b->node) {
    return a->node < b->node;
  }
  if(a->group != b->group) {
    return a->group < b->group;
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
  error_t err = E_FAULT;
  uint32_t i;
  uint16_t owner;

  // Follow unscheduled predecessors and discard any tail leading into the cycle.
  do {
    instance = &scheduler->registry.instances[index];
    diag->cycle[count] = instance->location;
    for(i = 0; i < count; i++) {
      if(!calcdata_before(&diag->cycle[i], &instance->location) &&
          !calcdata_before(&instance->location, &diag->cycle[i])) {
        diag->cycle_count = count - i + 1;
        memmove(diag->cycle, &diag->cycle[i], diag->cycle_count * sizeof(diag->cycle[0]));
        memmove(diag->keys, &diag->keys[i], (count - i) * sizeof(diag->keys[0]));
        diag->location = diag->cycle[0];
        diag->parameter = diag->keys[0];
        err = E_INVALACT;
        break;
      }
    }
    BREAK_IF(err == E_INVALACT);
    offset = instance->inputs - scheduler->inputs;
    for(i = 0; i < instance->inputs_count; i++) {
      owner = workspace.producer[offset + i];
      if(owner != UINT16_MAX && !workspace.scheduled[owner]) {
        diag->keys[count] = instance->inputs[i].id;
        index = owner;
        break;
      }
    }
    count++;
  } while(count <= scheduler->registry.count);

  return err;
}

static error_t calcdata_sort(ecu_core_calcdata_scheduler_t *scheduler)
{
  const ecu_core_calcdata_registry_t *registry = &scheduler->registry;
  uint32_t count = 0;
  uint32_t ready, pending;
  error_t err = E_OK;
  uint32_t i;
  const ecu_core_calcdata_instance_t *instance;
  uint32_t offset;
  uint32_t j;

  do {
    ready = pending = registry->count;
    for(i = 0; i < registry->count; i++) {
      if(!workspace.scheduled[i]) {
        pending = i;
        if(!workspace.degree[i] && (ready == registry->count ||
            calcdata_before(&registry->instances[i].location, &registry->instances[ready].location))) {
          ready = i;
        }
      }
    }
    BREAK_IF(pending == registry->count);
    BREAK_IF_ACTION(ready == registry->count, err = calcdata_cycle(scheduler, pending));

    workspace.scheduled[ready] = true;
    scheduler->items[count].process = registry->instances[ready].step->process;
    scheduler->items[count++].userdata = &registry->instances[ready];
    for(i = 0; i < registry->count; i++) {
      instance = &registry->instances[i];
      offset = instance->inputs - scheduler->inputs;

      for(j = 0; j < instance->inputs_count; j++) {
        if(workspace.producer[offset + j] == ready) {
          workspace.degree[i]--;
          break;
        }
      }
    }
  } while(count < registry->count);

  if(err == E_OK) {
    scheduler->plan.items = scheduler->items;
    scheduler->plan.count = count;
  }
  return err;
}

error_t calcdata_scheduler_build(const ecu_core_ctx_t *ctx, ecu_core_calcdata_scheduler_t *scheduler)
{
  const ecu_config_engine_calibration_t *cal;
  error_t err = E_OK;
  uint32_t i;

  do {
    BREAK_IF_ACTION(scheduler == NULL, err = E_PARAM);
    scheduler->plan = (ecu_core_calcdata_execution_plan_t){0};
    scheduler->previous_count = 0;
    scheduler->edges_count = 0;
    memset(&workspace, 0, sizeof(workspace));
    memset(workspace.producer, 0xFF, sizeof(workspace.producer));

    BREAK_IF_ACTION(ctx == NULL || ctx->calibration == NULL, err = E_PARAM);
    cal = ctx->calibration;
    BREAK_IF_ACTION(!cal->cylinders.cylinders_count || cal->cylinders.cylinders_count > ECU_CYLINDER_MAX, err = E_PARAM);
    for(i = 0; i < cal->cylinders.cylinders_count; i++) {
      BREAK_IF_ACTION(cal->cylinders.cylinders[i].bank >= cal->cylinders.banks_count, err = E_PARAM);
    }
    BREAK_IF(err != E_OK);
    for(i = 0; i < scheduler->registry.count; i++) {
      err = calcdata_configure(ctx, scheduler, i);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
    for(i = 0; i < scheduler->registry.count; i++) {
      err = calcdata_connect(scheduler, i);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
    err = calcdata_sort(scheduler);
  } while(0);

  if(scheduler != NULL) {
    if(err == E_OK) {
      memset(&scheduler->diagnostic, 0, sizeof(scheduler->diagnostic));
    }
    scheduler->diagnostic.error = err;
  }
  return err;
}

void calcdata_scheduler_execute(ecu_core_ctx_t *ctx, const ecu_core_calcdata_execution_plan_t *plan)
{
  uint32_t i;
  const ecu_core_calcdata_execution_item_t *item;

  for(i = 0; i < plan->count; i++) {
    item = &plan->items[i];

    item->process(ctx, item->userdata);
  }
}

void calcdata_scheduler_commit(ecu_core_calcdata_scheduler_t *scheduler)
{
  uint32_t i;

  for(i = 0; i < scheduler->previous_count; i++) {
    scheduler->previous[i].value = *scheduler->previous[i].source.value;
  }
}
