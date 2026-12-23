/*
 * trace.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "config_global.h"
#include "config_calcdata.h"
#include "config_tables.h"
#include "powermoding.h"
#include "calcdata_banked.h"
#include "calcdata_plan.h"
#include "calcdata_tables.h"
#include "config_io.h"
#include "config_cylinders.h"
#include "calcdata_scheduler.h"
#include <assert.h>
#include <stdio.h>

static ecu_core_ctx_t ctx;
static ecu_config_global_engine_t engine;
static timing_base_data_t timing;
static time_us_t now;
static ecu_core_runtime_value_ctx_t pool[240000];
static uint32_t used;
static ecu_core_calcdata_scheduler_t scheduler;
static ecu_core_calcdata_dependency_t limit_inputs[CALCDATA_INPUTS_MAX + 1];
static ecu_core_calcdata_step_t limit_steps[CALCDATA_STEPS_MAX + 1];
volatile time_us_t *g_time_timebase = &now;

error_t ecu_timings_base_get_crankshaft_data(ecu_timing_base_t instance, timing_base_data_crankshaft_t *data)
{
  *data = timing.crankshaft;
  return E_OK;
}

error_t ecu_timings_base_get_data(ecu_timing_base_t instance, timing_base_data_t *data)
{
  *data = timing;
  return E_OK;
}

error_t powermoding_mode_get(ecu_powermoding_mode_t *mode)
{
  *mode = POWERMODING_MODE_IGN_RUNDOWN;
  return E_OK;
}

error_t powermoding_power_shutdown_acquired(bool *value)
{
  *value = false;
  return E_OK;
}

void powermoding_clear_state_flag(ecu_powermoding_state_flag_t mask)
{
}

void powermoding_set_state_flag(ecu_powermoding_state_flag_t mask)
{
}

static void bind_instance(ecu_core_runtime_global_instance_parameters_ctx_t *instance)
{
  uint32_t d;

  for(d = 0; d < ECU_COMMON_READ_WRITE_MAX; d++) {
    assert(used + 128 <= ITEMSOF(pool));
    instance->params[d] = &pool[used];
    instance->count[d] = 128;
    used += 128;
  }
}

static void bind_parameters(ecu_core_runtime_global_parameters_ctx_t *params)
{
  uint32_t i;

  for(i = 0; i < ECU_BANK_MAX; i++) {
    bind_instance(&params->calcdata[ECU_CALCDATA_TYPE_BANK][i]);
  }
  bind_instance(&params->calcdata[ECU_CALCDATA_TYPE_GLOBAL][0]);
  for(i = 0; i < ECU_SENSOR_TYPE_MAX; i++) {
    bind_instance(&params->sensors[i][0]);
    bind_instance(&params->sensors[i][1]);
    bind_instance(&params->sensors[i][2]);
    bind_instance(&params->sensors[i][3]);
  }
  for(i = 0; i < ECU_TIMING_TYPE_MAX; i++) {
    bind_instance(&params->timings[i][0]);
  }
  for(i = 0; i < ECU_MODULE_TYPE_MAX; i++) {
    bind_instance(&params->modules[i][0]);
    bind_instance(&params->modules[i][1]);
  }
  for(i = 0; i < ECU_DEVICE_TYPE_MAX; i++) {
    bind_instance(&params->devices[i][0]);
    bind_instance(&params->devices[i][1]);
  }
}

static void initialize(uint32_t banks)
{
  ecu_config_engine_calibration_t *cal = &engine.calibration;
  uint32_t i;
  uint32_t c;
  error_t err;
  const ecu_core_calcdata_scheduler_t *plan;
  const ecu_core_calcdata_diagnostic_t *diag;

  memset(&ctx, 0, sizeof(ctx));
  memset(&engine, 0, sizeof(engine));
  memset(pool, 0, sizeof(pool));
  used = 0;
  now = 0;
  ctx.calibration = cal;
  ctx.engine_config = &engine;
  bind_parameters(&ctx.runtime.global.parameters);
  for(i = 0; i < ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX; i++) {
    bind_parameters(&ctx.runtime.global.parameters_virtual[i]);
  }
  assert(ecu_calibration_calcdata_get_default_config(0, &cal->calcdata) == E_OK);
  assert(ecu_calibration_tables_get_default_config(0, &cal->tables) == E_OK);
  ctx.runtime.global.banks_count = cal->cylinders.banks_count = banks;
  ctx.runtime.global.cylinders_count = cal->cylinders.cylinders_count = 4;
  cal->cylinders.engine_displacement = 1600.0f;
  for(c = 0; c < 4; c++) {
    cal->cylinders.cylinders[c].bank = c % banks;
  }
  cal->io.banked.global.common.sensor_iat[ECU_CONFIG_IO_IAT_MANIFOLD] = 1;
  core_calcdata_banked_apply(&ctx);
  err = calcdata_plan_configure(&ctx);
  if(err != E_OK) {

    assert(calcdata_plan_get(&plan) == E_OK);
    diag = &plan->diagnostic;
    fprintf(stderr, "error %d, node %u step %u input %u id %08x\n", err, diag->location.node,
        diag->location.step, diag->input, diag->parameter.id);
  }
  assert(err == E_OK);
}

error_t ecu_config_common_get_parameter_ptr_by_id(ecu_config_parameter_id_t id, ecu_core_runtime_value_ctx_t **value)
{
  ecu_core_runtime_global_parameters_ctx_t *params = &ctx.runtime.global.parameters;
  ecu_core_runtime_global_instance_parameters_ctx_t *instance;
  uint32_t type = id.bitfield.type;
  uint32_t index = id.bitfield.instance;

  switch(id.bitfield.entity) {
    case ECU_COMMON_ENTITY_SENSOR:
      RETURN_IF(type >= ITEMSOF(params->sensors) || index >= ITEMSOF(params->sensors[0]), E_PARAM);
      instance = &params->sensors[type][index];
      break;
    case ECU_COMMON_ENTITY_DEVICE:
      RETURN_IF(type >= ITEMSOF(params->devices) || index >= ITEMSOF(params->devices[0]), E_PARAM);
      instance = &params->devices[type][index];
      break;
    case ECU_COMMON_ENTITY_MODULE:
      RETURN_IF(type >= ITEMSOF(params->modules) || index >= ITEMSOF(params->modules[0]), E_PARAM);
      instance = &params->modules[type][index];
      break;
    case ECU_COMMON_ENTITY_TIMING:
      RETURN_IF(type >= ITEMSOF(params->timings) || index >= ITEMSOF(params->timings[0]), E_PARAM);
      instance = &params->timings[type][index];
      break;
    case ECU_COMMON_ENTITY_CALCDATA:
      RETURN_IF(type >= ITEMSOF(params->calcdata) || index >= ITEMSOF(params->calcdata[0]), E_PARAM);
      instance = &params->calcdata[type][index];
      break;
    default:
      return E_PARAM;
  }
  RETURN_IF(id.bitfield.parameter >= instance->count[id.bitfield.read_write], E_PARAM);
  *value = &instance->params[id.bitfield.read_write][id.bitfield.parameter];
  return E_OK;
}

static void test_resolver(void)
{
  ecu_core_calcdata_binding_t first, second;
  ecu_core_calcdata_parameter_ref_t ref = {
      .address = CALCDATA_ADDRESS_IO,
      .io = {
          .role = CALCDATA_IO_ROLE_IAT,
          .slot = ECU_CONFIG_IO_IAT_MANIFOLD,
          .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
          .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
          .read_write = ECU_COMMON_READ
      }
  };

  initialize(2);
  assert(calcdata_resolve(&ctx, 1, &ref, &first) == E_OK && first.id.bitfield.instance == 1);
  engine.calibration.io.banked.global.common.sensor_iat[0] = ECU_SENSOR_TEMPERATURE_MAX;
  assert(calcdata_resolve(&ctx, 1, &ref, &second) == E_OK && second.id.bitfield.instance == 0);
  engine.calibration.io.banked.banks[1].common.sensor_iat[0] = ECU_SENSOR_TEMPERATURE_MAX;
  assert(calcdata_resolve(&ctx, 1, &ref, &second) == E_NOTRDY);
  ref.io.slot = ECU_CONFIG_IO_IAT_MAX;
  assert(calcdata_resolve(&ctx, 1, &ref, &second) == E_PARAM);
  ref.address = CALCDATA_ADDRESS_DIRECT;
  ref.direct = first.id;
  ref.direct.bitfield.supported = true;
  assert(calcdata_resolve(&ctx, 1, &ref, &second) == E_OK && second.id.id == first.id.id);
  ref.address = CALCDATA_ADDRESS_GLOBAL;
  ref.global = ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW;
  assert(calcdata_resolve(&ctx, 0, &ref, &first) == E_OK);
  ref.address = CALCDATA_ADDRESS_BANK;
  ref.bank = (ecu_core_calcdata_bank_ref_t){
      .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD
  };
  assert(calcdata_resolve(&ctx, 0, &ref, &second) == E_OK && second.id.id != first.id.id);
  ref.bank.instance = ECU_BANK_MAX;
  assert(calcdata_resolve(&ctx, 0, &ref, &second) == E_PARAM);
}

static void noop(ecu_core_ctx_t *context, const void *userdata)
{
}

static error_t build_graph(const ecu_core_calcdata_node_t * const *roots, uint32_t count)
{
  error_t err = E_OK;

  do {
    memset(&scheduler, 0, sizeof(scheduler));
    err = calcdata_nodes_register(&scheduler.registry, roots, count, ctx.calibration->cylinders.banks_count);
    BREAK_IF(err != E_OK);
    err = calcdata_scheduler_build(&ctx, &scheduler);
  } while(0);

  return err;
}

static void test_graph(void)
{
  ecu_core_calcdata_parameter_ref_t outputs[] = {
      {
          .address = CALCDATA_ADDRESS_GLOBAL,
          .global = ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW
      },
      {
          .address = CALCDATA_ADDRESS_GLOBAL,
          .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE
      }
  };
  ecu_core_calcdata_dependency_t inputs[] = {
      {
          .parameter = outputs[1],
          .time = CALCDATA_DEPENDENCY_CURRENT
      },
      {
          .parameter = outputs[0],
          .time = CALCDATA_DEPENDENCY_PREVIOUS
      }
  };
  ecu_core_calcdata_step_t steps[] = {
      {
          .id = 0,
          .process = noop,
          .dependencies = inputs,
          .dependencies_count = 1,
          .outputs = outputs,
          .outputs_count = 1
      },
      {
          .id = 1,
          .process = noop,
          .dependencies = inputs + 1,
          .dependencies_count = 1,
          .outputs = outputs + 1,
          .outputs_count = 1
      }
  };
  ecu_core_calcdata_node_t node = {
      .id = CALCDATA_NODE_AIR,
      .steps = steps,
      .steps_count = 2
  };
  const ecu_core_calcdata_node_t *children[] = { &node };
  ecu_core_calcdata_node_t root = {
      .id = CALCDATA_NODE_ENGINE_STATE,
      .children = children,
      .children_count = 1
  };
  const ecu_core_calcdata_node_t *roots[] = { &root, &node };

  initialize(1);
  assert(build_graph(roots, 1) == E_OK);
  assert(scheduler.plan.count == 2 && scheduler.items[0].userdata == &scheduler.registry.instances[1]);
  assert(scheduler.previous_count == 1 && !scheduler.inputs[1].value->valid);
  ctx.runtime.global.parameters.calcdata[0][0].params[0][0].valid = true;
  assert(!scheduler.inputs[1].value->valid);
  calcdata_scheduler_commit(&scheduler);
  assert(scheduler.inputs[1].value->valid);
  ctx.runtime.global.parameters.calcdata[0][0].params[0][0].valid = false;
  calcdata_scheduler_commit(&scheduler);
  assert(!scheduler.inputs[1].value->valid);
  inputs[1].time = CALCDATA_DEPENDENCY_CURRENT;
  assert(build_graph(roots, 1) == E_INVALACT);
  assert(scheduler.diagnostic.cycle_count == 3 && !scheduler.plan.count);
  assert(build_graph(roots, 2) == E_EXISTS);
  steps[1].outputs = outputs;
  assert(build_graph(roots, 1) == E_EXISTS);
  steps[1].outputs_count = 0;
  assert(build_graph(roots, 1) == E_NOTRDY);
  children[0] = &root;
  assert(build_graph(roots, 1) == E_INVALACT);
  root.children_count = 0;
  assert(build_graph(roots, 1) == E_OK && !scheduler.plan.count);
}

static void process(void)
{
  ecu_core_runtime_value_ctx_t *params = ctx.runtime.global.parameters.timings[ECU_TIMING_TYPE_BASE][0].params[ECU_COMMON_READ];

  ctx.runtime.global.misc.calc_tick = now;
  params[ECU_TIMING_BASE_READ_PARAM_RPM].valid = timing.crankshaft.sensor_data.validity >= CKP_DATA_VALID;
  params[ECU_TIMING_BASE_READ_PARAM_RPM].value = timing.crankshaft.sensor_data.rpm;
  params[ECU_TIMING_BASE_READ_PARAM_PERIOD].valid = params[ECU_TIMING_BASE_READ_PARAM_RPM].valid;
  params[ECU_TIMING_BASE_READ_PARAM_PERIOD].value = timing.crankshaft.sensor_data.period;
  params[ECU_TIMING_BASE_READ_PARAM_REVS_COUNT].valid = true;
  params[ECU_TIMING_BASE_READ_PARAM_REVS_COUNT].value = timing.crankshaft.sensor_data.revs_count;
  calcdata_plan_process(&ctx);
  calcdata_plan_commit();
}

static void test_maps(void)
{
  ecu_config_calcdata_t *config = &engine.calibration.calcdata;
  ecu_config_calcdata_map_t *map = &config->maps[0];
  const ecu_core_runtime_value_ctx_t *bank;
  float base;
  float end;

  initialize(2);
  config->maps_count = 1;
  map->count = 1;
  map->overrides[0].table = CALCDATA_TABLE_KNOCK_WINDOW_START;
  map->overrides[0].table_index = ECU_CONFIG_TABLE_1D_16_60;
  assert(calcdata_plan_configure(&ctx) == E_OK);
  ctx.runtime.global.parameters.sensors[ECU_SENSOR_TYPE_CKP][0].params[ECU_COMMON_READ][ECU_SENSOR_CKP_READ_PARAM_RPM].valid = true;
  bank = ctx.runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  process();
  base = bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value;
  end = bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END].value;
  assert(base != end);
  assert(core_calcdata_map_request(1) == E_OK && core_calcdata_map_active() == 0);
  process();
  assert(core_calcdata_map_active() == 1 && bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value == end);
  assert(bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END].value == end);
  assert(core_calcdata_map_request(2) == E_PARAM);
  process();
  assert(core_calcdata_map_active() == 1);
  assert(core_calcdata_map_request(0) == E_OK);
  process();
  assert(bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value == base);
  map->count++;
  map->overrides[1] = map->overrides[0];
  assert(calcdata_plan_configure(&ctx) == E_EXISTS);
  map->count--;
  map->overrides[0].table_index = ECU_CONFIG_TABLE_1D_32_0;
  assert(calcdata_plan_configure(&ctx) == E_PARAM);
}

static void test_child_ids(void)
{
  ecu_core_calcdata_node_t children[2] = {0};
  const ecu_core_calcdata_node_t *refs[] = { &children[0], &children[1] };
  ecu_core_calcdata_node_t parents[] = {
      {
          .id = CALCDATA_NODE_ENGINE_STATE,
          .children = &refs[0],
          .children_count = 1
      },
      {
          .id = CALCDATA_NODE_AIR,
          .children = &refs[1],
          .children_count = 1
      }
  };
  const ecu_core_calcdata_node_t *roots[] = { &parents[0], &parents[1] };

  initialize(1);
  assert(build_graph(roots, 2) == E_OK);
  parents[0].children_count = 2;
  assert(build_graph(roots, 1) == E_EXISTS);
}

static void test_nodes(void)
{
  const ecu_core_calcdata_node_t *engine_node;
  const ecu_core_calcdata_scheduler_t *plan;
  uint32_t i;
  uint32_t matches;
  uint32_t j;

  initialize(2);
  assert(calcdata_plan_get(NULL) == E_PARAM);
  assert(calcdata_plan_get(&plan) == E_OK);
  assert(calcdata_engine_state_get_node(NULL) == E_PARAM);
  assert(calcdata_engine_state_get_node(&engine_node) == E_OK);
  assert(engine_node->id == CALCDATA_NODE_ENGINE_STATE && engine_node->children_count == 3);
  for(i = 0; i < engine_node->children_count; i++) {
    matches = 0;
    for(j = 0; j < plan->registry.nodes_count; j++) {
      if(plan->registry.nodes[j] == engine_node->children[i]) {
        assert(plan->registry.nodes[plan->registry.parent[j]] == engine_node);
        matches++;
      }
    }
    assert(matches == 1);
  }
  assert(plan->registry.count == plan->plan.count);
  for(i = 0; i < plan->registry.count; i++) {
    matches = 0;
    for(j = 0; j < plan->plan.count; j++) {
      matches += plan->items[j].userdata == &plan->registry.instances[i];
    }
    assert(matches == 1);
  }
}

static void test_limits(void)
{
  ecu_core_calcdata_node_t nodes[CALCDATA_DEPTH_MAX + 1] = {0};
  const ecu_core_calcdata_node_t *roots[CALCDATA_DEPTH_MAX + 1];
  ecu_core_calcdata_parameter_ref_t ref = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_SENSOR,
          .type = ECU_SENSOR_TYPE_CKP,
          .read_write = ECU_COMMON_READ,
          .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
      }
  };
  uint32_t i;
  const ecu_core_calcdata_instance_t *first;

  initialize(1);
  for(i = 0; i < ITEMSOF(nodes); i++) {
    roots[i] = &nodes[i];
    nodes[i].id = i;
    if(i < CALCDATA_DEPTH_MAX) {
      nodes[i].children = &roots[i + 1];
      nodes[i].children_count = 1;
    }
  }
  assert(build_graph(roots, 1) == E_OVERFLOW);
  nodes[0].children_count = 0;
  nodes[0].steps = limit_steps;
  for(i = 0; i < ITEMSOF(limit_steps); i++) {
    limit_steps[i].process = noop;
    limit_steps[i].id = i;
  }
  nodes[0].steps_count = CALCDATA_STEPS_MAX;
  assert(build_graph(roots, 1) == E_OK);
  nodes[0].steps_count++;
  assert(build_graph(roots, 1) == E_OVERFLOW);
  nodes[0].steps_count = 1;
  limit_steps[0].dependencies = limit_inputs;
  limit_steps[0].dependencies_count = CALCDATA_INPUTS_MAX;
  for(i = 0; i < ITEMSOF(limit_inputs); i++) {
    limit_inputs[i].parameter = ref;
  }
  assert(build_graph(roots, 1) == E_OK);
  limit_steps[0].dependencies_count++;
  assert(build_graph(roots, 1) == E_OVERFLOW);
  assert(scheduler.diagnostic.required == CALCDATA_INPUTS_MAX + 1);
  for(i = 0; i <= CALCDATA_PREVIOUS_MAX; i++) {
    limit_inputs[i].time = CALCDATA_DEPENDENCY_PREVIOUS;
    limit_inputs[i].parameter.direct.bitfield.parameter = i;
  }
  limit_steps[0].dependencies_count = CALCDATA_PREVIOUS_MAX + 1;
  assert(build_graph(roots, 1) == E_OVERFLOW);
  assert(scheduler.diagnostic.required == CALCDATA_PREVIOUS_MAX + 1);

  limit_steps[0].dependencies_count = 0;
  nodes[1].children_count = 0;
  nodes[1].steps = &limit_steps[1];
  nodes[1].steps_count = 1;
  for(i = 0; i < 2; i++) {
    assert(build_graph(roots, 2) == E_OK);
    first = scheduler.items[0].userdata;
    assert(first->location.node == nodes[0].id);
    roots[0] = &nodes[1];
    roots[1] = &nodes[0];
  }
}

static void test_defaults(void)
{
  const ecu_core_calcdata_scheduler_t *plan;
  uint32_t inputs = 0;
  uint32_t outputs = 0;
  uint32_t i;

  initialize(2);
  assert(calcdata_plan_get(&plan) == E_OK);
  assert(ecu_calibration_io_get_default_config(0, &engine.calibration.io) == E_OK);
  assert(ecu_calibration_cylinders_get_default_config(0, &engine.calibration.cylinders) == E_OK);
  assert(calcdata_plan_configure(&ctx) == E_OK);
  for(i = 0; i < plan->registry.count; i++) {
    inputs += plan->registry.instances[i].inputs_count;
    outputs += plan->registry.instances[i].outputs_count;
  }
  fprintf(stderr, "Default plan: %u/%u steps, %u edges, %u inputs, %u outputs, %u axes, %u previous slots\n",
      plan->plan.count, plan->registry.count, plan->edges_count, inputs, outputs, calcdata_tables_axes_count(), plan->previous_count);
  process();
  engine.calibration.calcdata.tables[CALCDATA_TABLE_IAT_ALPHA_CHARGE].axis_y.time = CALCDATA_DEPENDENCY_CURRENT;
  assert(calcdata_plan_configure(&ctx) == E_INVALACT);
  assert(plan->diagnostic.cycle_count >= 5 && !plan->plan.count);
  for(i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
    engine.calibration.calcdata.setup.iat_model.sensors[i].alpha_blending.model = CALCDATA_IAT_MODEL_MAF;
  }
  engine.calibration.calcdata.tables[CALCDATA_TABLE_IAT_ALPHA_CHARGE].axis_y.time = CALCDATA_DEPENDENCY_PREVIOUS;
  assert(calcdata_plan_configure(&ctx) == E_OK);
  engine.calibration.calcdata.tables[CALCDATA_TABLE_IAT_ALPHA_MAF].axis_x.time = CALCDATA_DEPENDENCY_CURRENT;
  assert(calcdata_plan_configure(&ctx) == E_INVALACT);
  assert(plan->diagnostic.cycle_count >= 6);
}

static void sample(uint32_t type, uint32_t instance, uint32_t param, float value)
{
  ecu_core_runtime_value_ctx_t *dest = ctx.runtime.global.parameters.sensors[type][instance].params[ECU_COMMON_READ];
  dest[param].valid = true;
  dest[param].value = value;
}

static void test_air(void)
{
  ecu_config_calcdata_t *config = &engine.calibration.calcdata;
  ecu_core_runtime_global_ctx_t *global = &ctx.runtime.global;
  ecu_core_runtime_value_ctx_t *external;
  ecu_core_runtime_value_ctx_t *diag;
  ecu_core_runtime_value_ctx_t *simulated;
  const ecu_core_runtime_value_ctx_t *first, *second, *results;
  ecu_config_calcdata_source_policy_t *policy;
  uint32_t maf;

  initialize(2);
  engine.calibration.io.banked.global.sensor_ect[ECU_CONFIG_IO_ECT_SECONDARY] = 1;
  config->setup.ect_model.calc_model = CALCDATA_ECT_CALC_MODEL_MAXIMAL;
  assert(calcdata_plan_configure(&ctx) == E_OK);
  first = global->parameters.calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  second = global->parameters.calcdata[ECU_CALCDATA_TYPE_BANK][1].params[ECU_COMMON_READ];
  results = global->parameters.calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];
  external = global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  diag = global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  simulated = global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  policy = &config->source_policies.instances[ECU_COMMON_ENTITY_CALCDATA][ECU_CALCDATA_TYPE_BANK][0][ECU_COMMON_READ];

  sample(ECU_SENSOR_TYPE_CKP, 0, ECU_SENSOR_CKP_READ_PARAM_RPM, 1500);
  sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE, 82);
  sample(ECU_SENSOR_TYPE_TEMPERATURE, 1, ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE, 96);
  sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 1);
  sample(ECU_SENSOR_TYPE_TEMPERATURE, 1, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 1);
  sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE, 0.6f);
  sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 1);
  sample(ECU_SENSOR_TYPE_TPS, 0, ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION, 25);
  sample(ECU_SENSOR_TYPE_TPS, 0, ECU_SENSOR_TPS_READ_PARAM_TRUSTED, 1);
  process();
  assert(results[ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE].value == 82);
  assert(first[ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL].valid && first[ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL].value == 0);
  sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 0);
  sample(ECU_SENSOR_TYPE_TEMPERATURE, 1, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 0);
  process();
  assert(first[ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL].valid && first[ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL].value == 1);
  assert(first[ECU_CALCDATA_BANK_READ_PARAM_IAT_TEMPERATURE].value == 96);
  assert(first[ECU_CALCDATA_BANK_READ_PARAM_IAT_TRUSTED].value == 0);
  sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 1);
  maf = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW;
  external[maf] = (ecu_core_runtime_value_ctx_t){
      .value = 111,
      .valid = true
  };
  *policy = CALCDATA_SOURCE_EXTERNAL_PREFERRED;
  process();
  assert(first[maf].value == 111 && second[maf].valid);
  assert(results[ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW].value == 111 + second[maf].value);
  *policy = CALCDATA_SOURCE_INTERNAL_ONLY;
  process();
  assert(first[maf].valid && first[maf].value != 111);
  *policy = CALCDATA_SOURCE_INTERNAL_PREFERRED;
  process();
  assert(first[maf].value != 111);
  *policy = CALCDATA_SOURCE_EXTERNAL_ONLY;
  process();
  assert(first[maf].value == 111);
  diag[maf] = (ecu_core_runtime_value_ctx_t){
      .value = 222,
      .valid = true
  };
  process();
  assert(first[maf].value == 222);
  simulated[maf] = (ecu_core_runtime_value_ctx_t){
      .value = 333,
      .valid = true
  };
  process();
  assert(first[maf].value == 333);
  *policy = CALCDATA_SOURCE_INTERNAL_ONLY;
  simulated[maf].valid = diag[maf].valid = false;
  sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 0);
  sample(ECU_SENSOR_TYPE_TPS, 0, ECU_SENSOR_TPS_READ_PARAM_TRUSTED, 0);
  process();
  assert(!first[maf].valid && !results[ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW].valid);
}

static void test_regulators(void)
{
  ecu_config_calcdata_setup_idle_t *idle = &engine.calibration.calcdata.setup.idle;
  uint32_t mode;
  ecu_bank_t i;
  const ecu_core_runtime_banked_misc_bank_ctx_t *bank;

  for(mode = CALCDATA_IDLE_REGULATOR_STEPPER; mode <= CALCDATA_IDLE_REGULATOR_ETC; mode++) {
    initialize(2);
    idle->regulator_mode = mode;
    idle->use_reg_pid_rpm = true;
    idle->use_reg_pid_maf = true;
    idle->use_ign_pid_rpm = true;
    assert(calcdata_plan_configure(&ctx) == E_OK);
    sample(ECU_SENSOR_TYPE_CKP, 0, ECU_SENSOR_CKP_READ_PARAM_RPM, 1500);
    sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE, 80);
    sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 1);
    sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE, 0.4f);
    sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 1);
    timing.crankshaft.sensor_data.validity = CKP_DATA_VALID;
    timing.crankshaft.sensor_data.rpm = 1500;
    timing.crankshaft.sensor_data.period = 40000;
    now = 10000;
    process();
    for(i = 0; i < 2; i++) {
      bank = &ctx.runtime.banked.misc.banks[i];
      assert(bank->ignition.pid_rpm.LastTime == now);
      assert(bank->etc.pid_rpm.LastTime == now && bank->stepper.pid_rpm.LastTime == now);
      assert(bank->etc.pid_maf.LastTime == now && bank->stepper.pid_maf.LastTime == now);
    }
    timing.crankshaft.sensor_data.validity = 0;
    now += 10000;
    process();
    assert(ctx.runtime.banked.misc.banks[0].etc.pid_rpm.I == 0);
    assert(ctx.runtime.banked.misc.banks[0].stepper.pid_rpm.I == 0);
    assert(ctx.runtime.banked.misc.banks[0].ignition.pid_rpm.I == 0);
  }
}

static void test_axes(void)
{
  ecu_config_calcdata_table_t *table = &engine.calibration.calcdata.tables[CALCDATA_TABLE_KNOCK_WINDOW_START];
  const ecu_core_runtime_value_ctx_t *bank;
  float *axis = engine.calibration.tables.tables_1d_8[0].table;
  float *values = engine.calibration.tables.tables_1d_8[1].table;
  uint32_t i;

  initialize(1);
  bank = ctx.runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  table->axis_x.table_index = ECU_CONFIG_TABLE_1D_8_0;
  assert(calcdata_plan_configure(&ctx) == E_PARAM);
  table->table_index = ECU_CONFIG_TABLE_1D_8_1;
  for(i = 0; i < 8; i++) {
    axis[i] = i * 100;
    values[i] = i;
  }
  axis[7] = axis[6];
  assert(calcdata_plan_configure(&ctx) == E_BADVALUE);
  axis[7] = 700;
  assert(calcdata_plan_configure(&ctx) == E_OK);
  process();
  assert(!bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].valid);
  sample(ECU_SENSOR_TYPE_CKP, 0, ECU_SENSOR_CKP_READ_PARAM_RPM, 150);
  process();
  assert(bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value == 1.5f);
  sample(ECU_SENSOR_TYPE_CKP, 0, ECU_SENSOR_CKP_READ_PARAM_RPM, 850);
  process();
  assert(bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value == 7);
}

int main(int argc, char **argv)
{
  const uint32_t speeds[] = {0, 200, 800, 1400, 3000, 250, 0};
  const ecu_core_runtime_value_ctx_t *bank;
  const ecu_core_runtime_value_ctx_t *global;
  uint32_t count;
  uint32_t i;
  const ecu_core_runtime_global_parameters_ctx_t *internal;
  const ecu_core_runtime_value_ctx_t *spark;
  const ecu_core_runtime_value_ctx_t *fuel;
  const ecu_core_runtime_value_ctx_t *knock;
  const ecu_core_runtime_value_ctx_t *etc;
  const ecu_core_runtime_value_ctx_t *stepper;

  if(argc == 1) {
    test_resolver();
    test_graph();
    test_nodes();
    test_child_ids();
    test_maps();
    test_limits();
    test_defaults();
    test_air();
    test_regulators();
    test_axes();
  }
  if(argc > 2) {
    puts("banks,rpm,spark_allowed,advance,fuel_allowed,mass,phase,knock_allowed,begin,end,etc,stepper,idle,econ");
  } else {
    puts("banks,rpm,runup,iat_valid,iat,charge_valid,charge,maf_valid,total_maf,mass_valid,mass");
  }
  for(count = 1; count <= ECU_BANK_MAX; count++) {
    initialize(count);
    if(argc > 1) {
      engine.calibration.calcdata.tables[CALCDATA_TABLE_IAT_DIRECT_INFLUENCE].axis_x.time = CALCDATA_DEPENDENCY_PREVIOUS;
      assert(calcdata_plan_configure(&ctx) == E_OK);
    }
    for(i = 0; i < ITEMSOF(speeds); i++) {
      now += 10000;
      timing.crankshaft.sensor_data.validity = speeds[i] ? CKP_DATA_VALID : 0;
      timing.crankshaft.sensor_data.rpm = speeds[i];
      timing.crankshaft.sensor_data.period = 10000;
      timing.crankshaft.sensor_data.revs_count = i;
      sample(ECU_SENSOR_TYPE_CKP, 0, ECU_SENSOR_CKP_READ_PARAM_RPM, speeds[i]);
      sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE, 80);
      sample(ECU_SENSOR_TYPE_TEMPERATURE, 0, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 1);
      sample(ECU_SENSOR_TYPE_TEMPERATURE, 1, ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE, 20 + i);
      sample(ECU_SENSOR_TYPE_TEMPERATURE, 1, ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED, 1);
      sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE, 0.4f + i * 0.08f);
      sample(ECU_SENSOR_TYPE_PRESSURE, 0, ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED, 1);
      sample(ECU_SENSOR_TYPE_APS, 0, ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION, 0);
      sample(ECU_SENSOR_TYPE_APS, 0, ECU_SENSOR_APS_READ_PARAM_TRUSTED, 1);
      process();
      bank = ctx.runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
      global = ctx.runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];
      if(argc > 2) {
        internal = &ctx.runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL];
        spark = internal->timings[ECU_TIMING_TYPE_IGNITION][0].params[ECU_COMMON_WRITE];
        fuel = internal->timings[ECU_TIMING_TYPE_INJECTION][0].params[ECU_COMMON_WRITE];
        knock = internal->timings[ECU_TIMING_TYPE_KNOCKWINDOW][0].params[ECU_COMMON_WRITE];
        etc = internal->modules[ECU_MODULE_TYPE_ETC][0].params[ECU_COMMON_WRITE];
        stepper = internal->devices[ECU_DEVICE_TYPE_STEPPER][0].params[ECU_COMMON_WRITE];

        printf("%u,%u,%.0f,%.5f,%.0f,%.5f,%.5f,%.0f,%.5f,%.5f,%.5f,%.5f,%.0f,%.0f\n", count, speeds[i],
            spark[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ALLOWED].value, spark[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ADVANCE].value,
            fuel[ECU_TIMING_INJECTION_WRITE_PARAM_B1_ALLOWED].value, fuel[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_MASS].value,
            fuel[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_PHASE].value, knock[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_ALLOWED].value,
            knock[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_START].value, knock[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_END].value,
            etc[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET].value, stepper[ECU_DEVICE_STEPPER_WRITE_PARAM_POS_TARGET].value,
            global[ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG].value, global[ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG].value);
        continue;
      }
      printf("%u,%u,%.0f,%u,%.5f,%u,%.5f,%u,%.5f,%u,%.5f\n", count, speeds[i],
          global[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG].value,
          bank[ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD].valid, bank[ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD].value,
          bank[ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE].valid, bank[ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE].value,
          global[ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW].valid, global[ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW].value,
          bank[ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS].valid, bank[ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS].value);
    }
  }

  return 0;
}
