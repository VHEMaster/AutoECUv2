/*
 * calcdata_timings.c
 *
 *  Created on: May 17, 2025
 *      Author: VHEMaster
 */

#include "calcdata_timings.h"
#include "config_global.h"

static void calcdata_timing_read_base(ecu_core_ctx_t *ctx, void *userdata);

#define CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx) ((ctx)->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL])

static void calcdata_timing_read_ignition(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_read_injection(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_read_cybalance(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_read_knockwindow(ecu_core_ctx_t *ctx, void *userdata);

static void calcdata_timing_write_ignition(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_write_injection(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_write_cybalance(ecu_core_ctx_t *ctx, void *userdata);
static void calcdata_timing_write_knockwindow(ecu_core_ctx_t *ctx, void *userdata);

static const ecu_core_calcdata_timings_ctx_t ecu_core_calcdata_timings_ctx = {
    .timings = {
        [ECU_TIMING_TYPE_BASE] = {
            .func_read = calcdata_timing_read_base,
        },
        [ECU_TIMING_TYPE_IGNITION] = {
            .func_read = calcdata_timing_read_ignition,
            .func_write = calcdata_timing_write_ignition,
            .userdata = NULL,
        },
        [ECU_TIMING_TYPE_INJECTION] = {
            .func_read = calcdata_timing_read_injection,
            .func_write = calcdata_timing_write_injection,
            .userdata = NULL,
        },
        [ECU_TIMING_TYPE_CYBALANCE] = {
            .func_read = calcdata_timing_read_cybalance,
            .func_write = calcdata_timing_write_cybalance,
            .userdata = NULL,
        },
        [ECU_TIMING_TYPE_KNOCKWINDOW] = {
            .func_read = calcdata_timing_read_knockwindow,
            .func_write = calcdata_timing_write_knockwindow,
            .userdata = NULL,
        },
    },
};

static void calcdata_timing_read_base(ecu_core_ctx_t *ctx, void *userdata)
{
  timing_base_data_crankshaft_t data = {0};
  ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx)
      .timings[ECU_TIMING_TYPE_BASE][ECU_TIMING_BASE_1].params[ECU_COMMON_READ];
  bool ready = ecu_timings_base_get_crankshaft_data(ECU_TIMING_BASE_1, &data) == E_OK;
  bool valid = ready && data.sensor_data.validity >= CKP_DATA_VALID;

  params[ECU_TIMING_BASE_READ_PARAM_RPM].value = data.sensor_data.rpm;
  params[ECU_TIMING_BASE_READ_PARAM_RPM].valid = valid;
  params[ECU_TIMING_BASE_READ_PARAM_PERIOD].value = data.sensor_data.period;
  params[ECU_TIMING_BASE_READ_PARAM_PERIOD].valid = valid && data.sensor_data.period > 0;
  params[ECU_TIMING_BASE_READ_PARAM_REVS_COUNT].value = data.sensor_data.revs_count;
  params[ECU_TIMING_BASE_READ_PARAM_REVS_COUNT].valid = ready;
}

void core_calcdata_timings_invalidate(ecu_core_ctx_t *ctx)
{
  timing_base_ctx_t *base;

  // Stop CKP callbacks before clearing pulses for the outgoing cylinders.
  ctx->runtime.global.topology.banks_count = 0;
  if(ecu_timings_get_base_ctx(ECU_TIMING_BASE_1, &base) == E_OK && base != NULL && base->runtime.configured) {
    timing_base_pulses_clean(base);
  }
  core_calcdata_timings_write(ctx);
  memset(&ctx->runtime.global.topology, 0, sizeof(ctx->runtime.global.topology));
}

void core_calcdata_timings_read(ecu_core_ctx_t *ctx)
{
  const ecu_core_calcdata_timing_ctx_t *timing_ctx;
  ecu_core_runtime_global_instance_parameters_ctx_t *parameters;
  bool enabled = false;

  for(uint32_t type = 0; type < ECU_TIMING_TYPE_MAX; type++) {
    timing_ctx = &ecu_core_calcdata_timings_ctx.timings[type];

    if(timing_ctx->func_read != NULL) {
      (void)ecu_timings_get_timing_enabled(type, 0, &enabled);
      if(enabled) {
        timing_ctx->func_read(ctx, timing_ctx->userdata);
      } else {
        parameters = &CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).timings[type][0];
        for(ecu_runtime_param_index_t p = 0; p < parameters->count[ECU_COMMON_READ]; p++) {
          parameters->params[ECU_COMMON_READ][p].valid = false;
        }
      }
    }
  }
}

void core_calcdata_timings_write(ecu_core_ctx_t *ctx)
{
  const ecu_core_calcdata_timing_ctx_t *timing_ctx;
  bool enabled = false;

  for(uint32_t type = 0; type < ECU_TIMING_TYPE_MAX; type++) {
    timing_ctx = &ecu_core_calcdata_timings_ctx.timings[type];

    (void)ecu_timings_get_timing_enabled(type, 0, &enabled);

    if(enabled && timing_ctx->func_write != NULL) {
      timing_ctx->func_write(ctx, timing_ctx->userdata);
    }
  }
}

static void calcdata_timing_read_ignition(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).timings[ECU_TIMING_TYPE_IGNITION][ECU_TIMING_IGNITION_1].params[ECU_COMMON_READ];
  ignition_runtime_ctx_t *dst_ctx;
  const ignition_runtime_group_ctx_t *runtime_gr;
  const ignition_runtime_group_cylinder_ctx_t *runtime_cy;
  ecu_timing_ignition_read_params_t param_index;
  ecu_timing_ignition_read_params_t param_index_base_gr;
  ecu_timing_ignition_read_params_t param_index_base_gr_cy;

  // TODO: assign proper instance
  err = ecu_timings_ignition_get_runtime_data_ptr(ECU_TIMING_IGNITION_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    BREAKPOINT(0);
  }

  for(int i = 0; i < IGNITION_CONFIG_GROUP_MAX; i++) {
    runtime_gr = &dst_ctx->groups[i];
    param_index_base_gr = ECU_TIMING_IGNITION_READ_PARAM_GR1_START + ((ECU_TIMING_IGNITION_READ_PARAM_GR1_END - ECU_TIMING_IGNITION_READ_PARAM_GR1_START + 1) * i);
    for(ecu_cylinder_t cy = 0; cy < ctx->runtime.global.topology.cylinders_count; cy++) {
      runtime_cy = &runtime_gr->cylinders[cy];
      param_index_base_gr_cy = param_index_base_gr + ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_START + ((ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_END - ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_START + 1) * cy);

      param_index = param_index_base_gr_cy + ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_SATURATION_TIME - ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->final_saturation_time;
      params_rd_ctx[param_index].valid = true;

      param_index = param_index_base_gr_cy + ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_ADVANCE - ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->final_advance;
      params_rd_ctx[param_index].valid = true;

      param_index = param_index_base_gr_cy + ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_ADVANCE_REQUESTED - ECU_TIMING_IGNITION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_gr->advance_requested_cy[cy];
      params_rd_ctx[param_index].valid = true;
    }
    param_index = param_index_base_gr + ECU_TIMING_IGNITION_READ_PARAM_GR1_SATURATION_TIME - ECU_TIMING_IGNITION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = runtime_gr->saturation_time;
    params_rd_ctx[param_index].valid = true;
  }
}

static void calcdata_timing_read_injection(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).timings[ECU_TIMING_TYPE_INJECTION][ECU_TIMING_INJECTION_1].params[ECU_COMMON_READ];
  injection_runtime_ctx_t *dst_ctx;
  const injection_runtime_group_cylinder_ctx_t *runtime_cy;
  ecu_timing_injection_read_params_t param_index;
  ecu_timing_injection_read_params_t param_index_base;
  ecu_timing_injection_read_params_t param_index_base_b;
  ecu_timing_injection_read_params_t param_index_base_cy;
  bool valid;

  // TODO: assign proper instance
  err = ecu_timings_injection_get_runtime_data_ptr(ECU_TIMING_INJECTION_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    return;
  }

  for(int i = 0; i < INJECTION_CONFIG_GROUP_MAX; i++) {
    param_index_base = ECU_TIMING_INJECTION_READ_PARAM_GR1_START + ((ECU_TIMING_INJECTION_READ_PARAM_GR1_END - ECU_TIMING_INJECTION_READ_PARAM_GR1_START + 1) * i);

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_PHASE_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].phase_mean;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_LAG_TIME - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].lag_time;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_TIME_INJECT_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].time_inject_mean;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_DUTYCYCLE_MAX - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].dutycycle_max;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_DUTYCYCLE_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].dutycycle_mean;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_ENRICHMENT_LATE_PHASE - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].enrichment_late_phase;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_INJECTOR_INPUT_PRESSURE_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].injector_input_pressure_mean;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_INJECTOR_OUTPUT_PRESSURE_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].injector_output_pressure_mean;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_INJECTOR_PRESSURE_DIFF_MEAN - ECU_TIMING_INJECTION_READ_PARAM_GR1_START;
    params_rd_ctx[param_index].value = dst_ctx->groups[i].injector_pressure_diff_mean;
    params_rd_ctx[param_index].valid = true;

    for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
      param_index_base_b = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_START + ((ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_END - ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_START + 1) * b);
      valid = dst_ctx->groups[i].initialized && b < ctx->runtime.global.topology.banks_count;

      param_index = param_index_base_b + ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_PERFORMANCE_CALC_STRATEGY - ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_START;
      params_rd_ctx[param_index].value = dst_ctx->groups[i].performance_calc_strategy_banked[b];
      params_rd_ctx[param_index].valid = valid;

      param_index = param_index_base_b + ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_INJECTOR_PRESSURE_DIFF - ECU_TIMING_INJECTION_READ_PARAM_GR1_B1_START;
      params_rd_ctx[param_index].value = dst_ctx->groups[i].injector_pressure_diff[b];
      params_rd_ctx[param_index].valid = valid;
    }

    for(ecu_cylinder_t cy = 0; cy < ctx->runtime.global.topology.cylinders_count; cy++) {
      runtime_cy = &dst_ctx->groups[i].cylinders[cy];
      param_index_base_cy = param_index_base + ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START + ((ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_END - ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START + 1) * cy);

      param_index = param_index_base_cy + ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_TIME_PULSE - ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->final_time_pulse;
      params_rd_ctx[param_index].valid = true;

      param_index = param_index_base_cy + ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_PHASE - ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->final_phase;
      params_rd_ctx[param_index].valid = true;

      param_index = param_index_base_cy + ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_TIME_INJECT - ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->time_inject;
      params_rd_ctx[param_index].valid = true;

      param_index = param_index_base_cy + ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_DUTYCYCLE - ECU_TIMING_INJECTION_READ_PARAM_GR1_CY1_START;
      params_rd_ctx[param_index].value = runtime_cy->dutycycle;
      params_rd_ctx[param_index].valid = true;
    }
  }
}

static void calcdata_timing_read_cybalance(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).timings[ECU_TIMING_TYPE_CYBALANCE][ECU_TIMING_CYBALANCE_1].params[ECU_COMMON_READ];
  cybalance_runtime_ctx_t *dst_ctx;
  ecu_timing_cybalance_read_params_t param_index;
  ecu_timing_cybalance_read_params_t param_index_base_cy;

  // TODO: assign proper instance
  err = ecu_timings_cybalance_get_runtime_data_ptr(ECU_TIMING_CYBALANCE_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    BREAKPOINT(0);
  }

  for(ecu_cylinder_t cy = 0; cy < ctx->runtime.global.topology.cylinders_count; cy++) {
    param_index_base_cy = ECU_TIMING_CYBALANCE_READ_PARAM_CY1_START + ((ECU_TIMING_CYBALANCE_READ_PARAM_CY1_END - ECU_TIMING_CYBALANCE_READ_PARAM_CY1_START + 1) * cy);

    param_index = param_index_base_cy + ECU_TIMING_CYBALANCE_READ_PARAM_CY1_BALANCE - ECU_TIMING_CYBALANCE_READ_PARAM_CY1_START;
    params_rd_ctx[param_index].value = dst_ctx->cylinders[cy].balance_value;
    params_rd_ctx[param_index].valid = true;

    param_index = param_index_base_cy + ECU_TIMING_CYBALANCE_READ_PARAM_CY1_BALANCE_NORMALIZED - ECU_TIMING_CYBALANCE_READ_PARAM_CY1_START;
    params_rd_ctx[param_index].value = dst_ctx->cylinders[cy].normalized_value;
    params_rd_ctx[param_index].valid = true;
  }
}

static void calcdata_timing_read_knockwindow(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).timings[ECU_TIMING_TYPE_CYBALANCE][ECU_TIMING_CYBALANCE_1].params[ECU_COMMON_READ];
  knockwindow_runtime_ctx_t *dst_ctx;

  // TODO: assign proper instance
  err = ecu_timings_knockwindow_get_runtime_data_ptr(ECU_TIMING_KNOCKWINDOW_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    BREAKPOINT(0);
  }

  // TODO: nothing to do
  (void)params_rd_ctx;
  (void)dst_ctx;
}

static void calcdata_timing_write_ignition(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params_wr_ctx = ctx->runtime.global.parameters.timings[ECU_TIMING_TYPE_IGNITION][ECU_TIMING_IGNITION_1].params[ECU_COMMON_WRITE];
  ignition_runtime_ctx_t *dst_ctx;
  ignition_runtime_input_ctx_t *input_ctx;
  ecu_timing_ignition_write_params_t param_index;
  ecu_timing_ignition_write_params_t param_index_base;

  // TODO: assign proper instance
  err = ecu_timings_ignition_get_runtime_data_ptr(ECU_TIMING_IGNITION_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    return;
  }

  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    input_ctx = &dst_ctx->input_banked[b];
    param_index_base = ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + ((ECU_TIMING_IGNITION_WRITE_PARAM_B1_END - ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + 1) * b);

    param_index = param_index_base + ECU_TIMING_IGNITION_WRITE_PARAM_B1_ALLOWED - ECU_TIMING_IGNITION_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->allowed.value = params_wr_ctx[param_index].value;
    }
    input_ctx->allowed.valid = params_wr_ctx[param_index].valid;
    param_index = param_index_base + ECU_TIMING_IGNITION_WRITE_PARAM_B1_ADVANCE - ECU_TIMING_IGNITION_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->ignition_advance.value = params_wr_ctx[param_index].value;
    }
    input_ctx->ignition_advance.valid = params_wr_ctx[param_index].valid;
  }
  for(ecu_cylinder_t cy = 0; cy < ctx->runtime.global.topology.cylinders_count; cy++) {
    dst_ctx->advance_additive[cy] = ecu_get_value_safe(&params_wr_ctx[ECU_TIMING_IGNITION_WRITE_PARAM_CY1_ADVANCE_ADDITIVE + cy], 0.0f);
  }
}

static void calcdata_timing_write_injection(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params_wr_ctx = ctx->runtime.global.parameters.timings[ECU_TIMING_TYPE_INJECTION][ECU_TIMING_INJECTION_1].params[ECU_COMMON_WRITE];
  injection_runtime_ctx_t *dst_ctx;
  injection_runtime_input_ctx_t *input_ctx;
  ecu_timing_injection_write_params_t param_index;
  ecu_timing_injection_write_params_t param_index_base;

  // TODO: assign proper instance
  err = ecu_timings_injection_get_runtime_data_ptr(ECU_TIMING_INJECTION_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    return;
  }

  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    input_ctx = &dst_ctx->input_banked[b];
    param_index_base = ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + ((ECU_TIMING_INJECTION_WRITE_PARAM_B1_END - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + 1) * b);

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_ALLOWED - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->allowed.value = params_wr_ctx[param_index].value;
    }
    input_ctx->allowed.valid = params_wr_ctx[param_index].valid;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_MASS - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->injection_mass.value = params_wr_ctx[param_index].value;
    }
    input_ctx->injection_mass.valid = params_wr_ctx[param_index].valid;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_PHASE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->injection_phase.value = params_wr_ctx[param_index].value;
    }
    input_ctx->injection_phase.valid = params_wr_ctx[param_index].valid;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    input_ctx->fuel_pressures[ECU_CONFIG_IO_FPS_PRIMARY] = params_wr_ctx[param_index];

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_BAROMETRIC_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    input_ctx->barometric_pressures[ECU_CONFIG_IO_BPS_PRIMARY] = params_wr_ctx[param_index];

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_MANIFOLD_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    input_ctx->manifold_pressures[ECU_CONFIG_IO_MAP_MANIFOLD] = params_wr_ctx[param_index];

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_THROTTLE_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    input_ctx->manifold_pressures[ECU_CONFIG_IO_MAP_THROTTLE] = params_wr_ctx[param_index];

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_TEMPERATURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    input_ctx->fuel_temperatures[ECU_CONFIG_IO_FTS_PRIMARY] = params_wr_ctx[param_index];
  }
  for(ecu_cylinder_t cy = 0; cy < ctx->runtime.global.topology.cylinders_count; cy++) {
    dst_ctx->fuel_factor[cy] = ecu_get_value_safe(&params_wr_ctx[ECU_TIMING_INJECTION_WRITE_PARAM_CY1_FUEL_FACTOR + cy], 1.0f);
  }
}

static void calcdata_timing_write_cybalance(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params_wr_ctx = ctx->runtime.global.parameters.timings[ECU_TIMING_TYPE_CYBALANCE][ECU_TIMING_CYBALANCE_1].params[ECU_COMMON_WRITE];
  cybalance_runtime_ctx_t *dst_ctx;

  // TODO: assign proper instance
  err = ecu_timings_cybalance_get_runtime_data_ptr(ECU_TIMING_CYBALANCE_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    BREAKPOINT(0);
  }

  // TODO: nothing to do
  (void)params_wr_ctx;
  (void)dst_ctx;
}

static void calcdata_timing_write_knockwindow(ecu_core_ctx_t *ctx, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params_wr_ctx = ctx->runtime.global.parameters.timings[ECU_TIMING_TYPE_KNOCKWINDOW][ECU_TIMING_KNOCKWINDOW_1].params[ECU_COMMON_WRITE];
  knockwindow_runtime_ctx_t *dst_ctx;
  knockwindow_runtime_input_ctx_t *input_ctx;
  ecu_timing_knockwindow_write_params_t param_index;
  ecu_timing_knockwindow_write_params_t param_index_base;

  // TODO: assign proper instance
  err = ecu_timings_knockwindow_get_runtime_data_ptr(ECU_TIMING_KNOCKWINDOW_1, &dst_ctx);
  if(err != E_OK || dst_ctx == NULL) {
    BREAKPOINT(0);
  }

  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    input_ctx = &dst_ctx->input_banked[b];
    param_index_base = ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START + ((ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_END - ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START + 1) * b);

    param_index = param_index_base + ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_ALLOWED - ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->allowed.value = params_wr_ctx[param_index].value;
    }
    input_ctx->allowed.valid = params_wr_ctx[param_index].valid;

    param_index = param_index_base + ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_START - ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->knock_window_start.value = params_wr_ctx[param_index].value;
    }
    input_ctx->knock_window_start.valid = params_wr_ctx[param_index].valid;

    param_index = param_index_base + ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_END - ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START;
    if(params_wr_ctx[param_index].valid) {
      input_ctx->knock_window_end.value = params_wr_ctx[param_index].value;
    }
    input_ctx->knock_window_end.valid = params_wr_ctx[param_index].valid;
  }
}
