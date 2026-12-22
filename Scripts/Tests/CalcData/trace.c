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
#include "calcdata_scheduler.h"
#include <assert.h>
#include <stdio.h>

static ecu_core_ctx_t ctx;
static ecu_config_global_engine_t engine;
static timing_base_data_t timing;
static time_us_t now;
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

static ecu_core_runtime_value_ctx_t pool[240000];
static uint32_t used;

static void bind_instance(ecu_core_runtime_global_instance_parameters_ctx_t *instance)
{
  for(uint32_t d = 0; d < ECU_COMMON_READ_WRITE_MAX; d++) {
    assert(used + 128 <= ITEMSOF(pool));
    instance->params[d] = &pool[used];
    instance->count[d] = 128;
    used += 128;
  }
}

static void bind_parameters(ecu_core_runtime_global_parameters_ctx_t *params)
{
  for(uint32_t i = 0; i < ECU_BANK_MAX; i++) {
    bind_instance(&params->calcdata[ECU_CALCDATA_TYPE_BANK][i]);
  }
  bind_instance(&params->calcdata[ECU_CALCDATA_TYPE_GLOBAL][0]);
  for(uint32_t i = 0; i < ECU_SENSOR_TYPE_MAX; i++) {
    bind_instance(&params->sensors[i][0]);
    bind_instance(&params->sensors[i][1]);
  }
  for(uint32_t i = 0; i < ECU_TIMING_TYPE_MAX; i++) {
    bind_instance(&params->timings[i][0]);
  }
  for(uint32_t i = 0; i < ECU_MODULE_TYPE_MAX; i++) {
    bind_instance(&params->modules[i][0]);
    bind_instance(&params->modules[i][1]);
  }
  for(uint32_t i = 0; i < ECU_DEVICE_TYPE_MAX; i++) {
    bind_instance(&params->devices[i][0]);
    bind_instance(&params->devices[i][1]);
  }
}

static void initialize(uint32_t banks)
{
  ecu_config_engine_calibration_t *cal = &engine.calibration;

  memset(&ctx, 0, sizeof(ctx));
  memset(&engine, 0, sizeof(engine));
  memset(pool, 0, sizeof(pool));
  used = 0;
  now = 0;
  ctx.calibration = cal;
  ctx.engine_config = &engine;
  bind_parameters(&ctx.runtime.global.parameters);
  for(uint32_t i = 0; i < ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX; i++) {
    bind_parameters(&ctx.runtime.global.parameters_virtual[i]);
  }
  assert(ecu_calibration_calcdata_get_default_config(0, &cal->calcdata) == E_OK);
  assert(ecu_calibration_tables_get_default_config(0, &cal->tables) == E_OK);
  ctx.runtime.global.banks_count = cal->cylinders.banks_count = banks;
  ctx.runtime.global.cylinders_count = cal->cylinders.cylinders_count = 4;
  cal->cylinders.engine_displacement = 1600.0f;
  for(uint32_t c = 0; c < 4; c++) {
    cal->cylinders.cylinders[c].bank = c % banks;
  }
  cal->io.banked.global.common.sensor_iat[ECU_CONFIG_IO_IAT_MANIFOLD] = 1;
  core_calcdata_banked_apply(&ctx);
  error_t err = calcdata_plan_configure(&ctx);
  if(err != E_OK) {
    const ecu_core_calcdata_diagnostic_t *diag = &calcdata_plan_get()->diagnostic;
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
  ref.bank = (ecu_core_calcdata_bank_ref_t){ .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD };
  assert(calcdata_resolve(&ctx, 0, &ref, &second) == E_OK && second.id.id != first.id.id);
  ref.bank.instance = ECU_BANK_MAX;
  assert(calcdata_resolve(&ctx, 0, &ref, &second) == E_PARAM);
}

static ecu_core_calcdata_scheduler_t scheduler;

static void noop(ecu_core_ctx_t *context, const void *userdata)
{
}

static void test_graph(void)
{
  ecu_core_calcdata_parameter_ref_t outputs[] = {
      { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW },
      { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE }
  };
  ecu_core_calcdata_dependency_t inputs[] = {
      { .parameter = outputs[1], .time = CALCDATA_DEPENDENCY_CURRENT },
      { .parameter = outputs[0], .time = CALCDATA_DEPENDENCY_PREVIOUS }
  };
  ecu_core_calcdata_step_t steps[] = {
      { .id = 0, .process = noop, .dependencies = inputs, .dependencies_count = 1, .outputs = outputs, .outputs_count = 1 },
      { .id = 1, .process = noop, .dependencies = inputs + 1, .dependencies_count = 1, .outputs = outputs + 1, .outputs_count = 1 }
  };
  ecu_core_calcdata_node_t node = { .id = CALCDATA_NODE_AIR, .steps = steps, .steps_count = 2 };
  const ecu_core_calcdata_node_t *children[] = { &node };
  ecu_core_calcdata_node_t root = { .id = CALCDATA_NODE_ENGINE_STATE, .children = children, .children_count = 1 };
  const ecu_core_calcdata_node_t *roots[] = { &root, &node };

  initialize(1);
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_OK);
  assert(scheduler.plan.count == 2 && scheduler.items[0].userdata == &scheduler.registry.instances[1]);
  assert(scheduler.history_count == 1 && !scheduler.inputs[1].value->valid);
  ctx.runtime.global.parameters.calcdata[0][0].params[0][0].valid = true;
  assert(!scheduler.inputs[1].value->valid);
  calcdata_scheduler_commit(&scheduler);
  assert(scheduler.inputs[1].value->valid);
  ctx.runtime.global.parameters.calcdata[0][0].params[0][0].valid = false;
  calcdata_scheduler_commit(&scheduler);
  assert(!scheduler.inputs[1].value->valid);
  inputs[1].time = CALCDATA_DEPENDENCY_CURRENT;
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_INVALACT);
  assert(scheduler.diagnostic.cycle_count == 3 && !scheduler.plan.count);
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 2) == E_EXISTS);
  steps[1].outputs = outputs;
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_EXISTS);
  steps[1].outputs_count = 0;
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_NOTRDY);
  children[0] = &root;
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_INVALACT);
  root.children_count = 0;
  assert(calcdata_scheduler_build(&ctx, &scheduler, roots, 1) == E_OK && !scheduler.plan.count);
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

  initialize(2);
  config->maps_count = 1;
  map->count = 1;
  map->overrides[0].table = CALCDATA_TABLE_KNOCK_WINDOW_START;
  map->overrides[0].table_index = ECU_CONFIG_TABLE_1D_16_60;
  assert(calcdata_plan_configure(&ctx) == E_OK);
  ctx.runtime.global.parameters.sensors[ECU_SENSOR_TYPE_CKP][0].params[ECU_COMMON_READ][ECU_SENSOR_CKP_READ_PARAM_RPM].valid = true;
  bank = ctx.runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][0].params[ECU_COMMON_READ];
  process();
  float base = bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START].value;
  float end = bank[ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END].value;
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

static void test_flags(void)
{
  const ecu_core_calcdata_scheduler_t *plan = calcdata_plan_get();

  initialize(2);
  for(uint32_t mask = 0; mask < 512; mask++) {
    ecu_config_calcdata_processing_flags_t flags = {
        .disable_engine = mask & 1,
        .disable_air = mask & 2,
        .disable_idle = mask & 4,
        .disable_ignition = mask & 8,
        .disable_injection = mask & 16,
        .disable_etc = mask & 32,
        .disable_stepper = mask & 64,
        .disable_knockwindow = mask & 128,
        .disable_startup = mask & 256
    };
    bool seen[CALCDATA_NODE_MAX] = {0};

    engine.calibration.calcdata.processing_flags = flags;
    assert(calcdata_plan_configure(&ctx) == E_OK);
    assert((plan->plan.count == 0) == flags.disable_engine);
    for(uint32_t i = 0; i < plan->plan.count; i++) {
      const ecu_core_calcdata_instance_t *step = plan->items[i].userdata;
      seen[step->location.node] = true;
    }
    if(!flags.disable_engine) {
      assert(seen[CALCDATA_NODE_AIR] == !flags.disable_air);
      assert(seen[CALCDATA_NODE_TPS] == !flags.disable_idle);
      assert(seen[CALCDATA_NODE_IGNITION] == !flags.disable_ignition);
      assert(seen[CALCDATA_NODE_INJECTION] == !flags.disable_injection);
      assert(seen[CALCDATA_NODE_ETC] == !flags.disable_etc);
      assert(seen[CALCDATA_NODE_STEPPER] == !flags.disable_stepper);
      assert(seen[CALCDATA_NODE_KNOCK_WINDOW] == !flags.disable_knockwindow);
      assert(seen[CALCDATA_NODE_ENGINE_STATE]);
    }
    process();
  }
}

static void sample(uint32_t type, uint32_t instance, uint32_t param, float value)
{
  ecu_core_runtime_value_ctx_t *dest = ctx.runtime.global.parameters.sensors[type][instance].params[ECU_COMMON_READ];
  dest[param].valid = true;
  dest[param].value = value;
}

int main(int argc, char **argv)
{
  const uint32_t speeds[] = {0, 200, 800, 1400, 3000, 250, 0};
  const ecu_core_runtime_value_ctx_t *bank;
  const ecu_core_runtime_value_ctx_t *global;

  test_resolver();
  test_graph();
  test_flags();
  test_maps();
  puts("banks,rpm,runup,iat_valid,iat,charge_valid,charge,maf_valid,total_maf,mass_valid,mass");
  for(uint32_t count = 1; count <= ECU_BANK_MAX; count++) {
    initialize(count);
    if(argc > 1) {
      engine.calibration.calcdata.tables[CALCDATA_TABLE_IAT_DIRECT_INFLUENCE].axis_x.time = CALCDATA_DEPENDENCY_PREVIOUS;
      assert(calcdata_plan_configure(&ctx) == E_OK);
    }
    for(uint32_t i = 0; i < ITEMSOF(speeds); i++) {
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
