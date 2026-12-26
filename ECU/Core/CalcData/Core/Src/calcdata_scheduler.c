/*
 * calcdata_scheduler.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_scheduler.h"
#include "config_global.h"

#define CALCDATA_DEGREE_SCHEDULED UINT16_MAX

STATIC_ASSERT(CALCDATA_STEPS_MAX < CALCDATA_DEGREE_SCHEDULED, "CalcData predecessor count");

typedef struct {
    uint32_t inputs;
    uint32_t outputs;
    uint16_t producer[CALCDATA_INPUTS_MAX];
    uint16_t degree[CALCDATA_STEPS_MAX];
}ecu_core_calcdata_workspace_t;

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

  do {
    slot = NULL;
    for(uint32_t i = 0; i < scheduler->previous_count; i++) {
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
    err = calcdata_resolve(builder->ctx, instance->location.bank, instance->location.cylinder,
        &input->parameter, binding);
    scheduler->diagnostic.parameter = binding->id;
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(input->time == CALCDATA_DEPENDENCY_CURRENT &&
        binding->id.bitfield.read_write == ECU_COMMON_WRITE, err = E_PARAM);
    if(input->time == CALCDATA_DEPENDENCY_PREVIOUS) {
      err = calcdata_previous(scheduler, binding);
      BREAK_IF(err != E_OK);
    }
    workspace.inputs++;
    instance->inputs_count++;
  } while(0);

  return err;
}

static uint32_t calcdata_output_index(const ecu_core_calcdata_scheduler_t *scheduler, uint32_t key)
{
  uint32_t first = 0;
  uint32_t end = workspace.outputs;
  const ecu_core_calcdata_output_index_t *index = &scheduler->output_index;
  uint32_t mid;

  while(first < end) {
    mid = first + (end - first) / 2;
    if(scheduler->outputs[index->sorted[mid]].id.id < key) {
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
  ecu_core_calcdata_output_index_t *index = &scheduler->output_index;

  do {
    err = calcdata_capacity(scheduler, workspace.outputs, CALCDATA_OUTPUTS_MAX);
    BREAK_IF(err != E_OK);
    binding = &scheduler->outputs[workspace.outputs];
    err = calcdata_resolve(builder->ctx, instance->location.bank, instance->location.cylinder,
        output, binding);
    scheduler->diagnostic.parameter = binding->id;
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION((binding->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA) !=
        (binding->id.bitfield.read_write == ECU_COMMON_READ), err = E_PARAM);
    pos = calcdata_output_index(scheduler, binding->id.id);
    if(pos < workspace.outputs && scheduler->outputs[index->sorted[pos]].id.id == binding->id.id) {
      scheduler->diagnostic.other = scheduler->registry.instances[index->owner[index->sorted[pos]]].location;
      err = E_EXISTS;
      break;
    }
    memmove(&index->sorted[pos + 1], &index->sorted[pos], (workspace.outputs - pos) * sizeof(index->sorted[0]));
    index->sorted[pos] = workspace.outputs;
    index->owner[workspace.outputs++] = instance - scheduler->registry.instances;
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

  do {
    scheduler->diagnostic.location = instance->location;
    instance->inputs_count = 0;
    instance->outputs_count = 0;
    instance->inputs = &scheduler->inputs[workspace.inputs];
    instance->outputs = &scheduler->outputs[workspace.outputs];
    for(uint32_t i = 0; i < step->dependencies_count; i++) {
      err = calcdata_builder_input(&builder, &step->dependencies[i]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    if(step->configure) {
      err = step->configure(ctx, &builder);
      BREAK_IF(err != E_OK);
    }

    for(uint32_t i = 0; i < step->outputs_count; i++) {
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
  const ecu_core_calcdata_binding_t *input;
  uint32_t j;
  uint16_t owner;

  do {
    for(uint32_t i = 0; i < instance->inputs_count; i++) {
      input = &instance->inputs[i];

      scheduler->diagnostic.location = instance->location;
      scheduler->diagnostic.input = i;
      scheduler->diagnostic.parameter = input->id;
      j = calcdata_output_index(scheduler, input->id.id);
      if(j == workspace.outputs || scheduler->outputs[scheduler->output_index.sorted[j]].id.id != input->id.id) {
        BREAK_IF_ACTION(input->id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA ||
            input->id.bitfield.read_write == ECU_COMMON_WRITE, err = E_NOTRDY);
        continue;
      }

      j = scheduler->output_index.sorted[j];
      owner = scheduler->output_index.owner[j];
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

  if(a->bank != b->bank) {
    return a->bank < b->bank;
  }

  return a->cylinder < b->cylinder;
}

static error_t calcdata_cycle(ecu_core_calcdata_scheduler_t *scheduler, uint32_t index)
{
  ecu_core_calcdata_diagnostic_t *diag = &scheduler->diagnostic;
  const ecu_core_calcdata_instance_t *instance;
  uint32_t count = 0;
  uint32_t offset;
  error_t err = E_FAULT;
  uint16_t owner;

  do {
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
        err = E_INVALACT;
        break;
      }
    }
    BREAK_IF(err == E_INVALACT);
    offset = instance->inputs - scheduler->inputs;
    for(uint32_t i = 0; i < instance->inputs_count; i++) {
      owner = workspace.producer[offset + i];
      if(owner != UINT16_MAX && workspace.degree[owner] != CALCDATA_DEGREE_SCHEDULED) {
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
  const ecu_core_calcdata_instance_t *instance;
  uint32_t offset;

  do {
    ready = pending = registry->count;
    for(uint32_t i = 0; i < registry->count; i++) {
      if(workspace.degree[i] != CALCDATA_DEGREE_SCHEDULED) {
        pending = i;
        if(!workspace.degree[i] && (ready == registry->count ||
            calcdata_before(&registry->instances[i].location, &registry->instances[ready].location))) {
          ready = i;
        }
      }
    }
    BREAK_IF(pending == registry->count);
    BREAK_IF_ACTION(ready == registry->count, err = calcdata_cycle(scheduler, pending));

    workspace.degree[ready] = CALCDATA_DEGREE_SCHEDULED;
    scheduler->items[count].remaining = 0;
    scheduler->items[count].process = registry->instances[ready].step->process;
    scheduler->items[count++].userdata = &registry->instances[ready];
    for(uint32_t i = 0; i < registry->count; i++) {
      instance = &registry->instances[i];
      offset = instance->inputs - scheduler->inputs;

      for(uint32_t j = 0; j < instance->inputs_count; j++) {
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
    for(uint32_t i = 0; i < cal->cylinders.cylinders_count; i++) {
      BREAK_IF_ACTION(cal->cylinders.setup.cylinders[i].bank >= cal->cylinders.banks_count, err = E_PARAM);
    }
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

    // All producer links are resolved. Sorting can reuse the output index for plan items.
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
  ecu_core_calcdata_execution_item_t *item;
  const ecu_core_calcdata_instance_t *instance;
  ecu_config_parameter_id_t id;
  const ecu_core_runtime_value_ctx_t *internal;
  time_delta_ms_t interval;

  for(uint32_t i = 0; i < plan->count; i++) {
    item = &plan->items[i];

    instance = item->userdata;
    if(!item->remaining) {
      interval = instance->step->interval_ms;
      item->remaining = interval > 1 ? interval - 1 : 0;
      item->process(ctx, instance);
    } else {
      item->remaining--;
      // Hold the internal sample, but arbitrate external and diagnostic inputs every tick.
      for(uint32_t j = 0; j < instance->outputs_count; j++) {
        id = instance->outputs[j].id;
        CONTINUE_IF(id.bitfield.entity != ECU_COMMON_ENTITY_CALCDATA);
        internal = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
            .calcdata[id.bitfield.type][id.bitfield.instance].params[ECU_COMMON_READ];
        calcdata_virtual_publish(ctx, id.bitfield.type, id.bitfield.instance, id.bitfield.parameter,
            &internal[id.bitfield.parameter]);
      }
    }
  }
}

void calcdata_scheduler_commit(ecu_core_calcdata_scheduler_t *scheduler)
{
  for(uint32_t i = 0; i < scheduler->previous_count; i++) {
    scheduler->previous[i].value = *scheduler->previous[i].source.value;
  }
}
