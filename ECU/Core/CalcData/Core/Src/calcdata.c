/*
 * calcdata.c
 *
 *  Created on: Feb 16, 2025
 *      Author: VHEMaster
 */

#include "calcdata.h"
#include "config_global.h"

#include "calcdata_sensors.h"
#include "calcdata_devices.h"
#include "calcdata_modules.h"
#include "calcdata_timings.h"
#include "calcdata_banked.h"
#include "calcdata_virtual.h"

#include "calcdata_graph.h"
#include "calcdata_inputs.h"
#include "calcdata_inputs_sensors.h"
#include "calcdata_inputs_calc.h"
#include "calcdata_outputs.h"

#include "calcdata_proc.h"
#include "calcdata_simulation.h"
#include "calcdata_flags.h"

static void calcdata_prepare(ecu_core_ctx_t *ctx);
static void calcdata_invalidate(ecu_core_ctx_t *ctx);
static void calcdata_process(ecu_core_ctx_t *ctx);
static void calcdata_inputs_read(ecu_core_ctx_t *ctx);
static void calcdata_inputs_write(ecu_core_ctx_t *ctx);
static void calcdata_inputs_read_internal(ecu_core_ctx_t *ctx);
static void calcdata_inputs_write_internal(ecu_core_ctx_t *ctx);

TIME_MSMT_TYPE time_calcdata = {0};

error_t core_calcdata_init(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    err = core_calcdata_proc_init(ctx);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

void core_calcdata_loop_slow(ecu_core_ctx_t *ctx)
{
  ecu_config_common_external_read();
  core_calcdata_simulation(ctx);

  TIME_MSMT_START(&time_calcdata);

  calcdata_prepare(ctx);
  calcdata_invalidate(ctx);

  calcdata_inputs_read(ctx);
  calcdata_virtual_prepare_write(ctx);

  const ecu_config_calcdata_processing_flags_t *processing = &ctx->calibration->calcdata.processing_flags;
  if(!processing->disable_engine) {
    if(processing->disable_air || processing->disable_idle || processing->disable_ignition ||
        processing->disable_injection || processing->disable_etc || processing->disable_stepper ||
        processing->disable_knockwindow || processing->disable_startup) {
      calcdata_virtual_read_calcdata(ctx, true);
    }
    core_calcdata_banked_apply(ctx);
    calcdata_process(ctx);
  } else {
    calcdata_virtual_read_calcdata(ctx, false);
    calcdata_flags_update(ctx);

    ctx->runtime.global.misc.calc_tick_last = time_now_us();
  }

  calcdata_inputs_write(ctx);

  TIME_MSMT_STOP(&time_calcdata);
}

STATIC_INLINE void calcdata_prepare(ecu_core_ctx_t *ctx)
{
  ctx->runtime.global.cylinders_count = ctx->calibration->cylinders.cylinders_count;
  ctx->runtime.global.banks_count = ctx->calibration->cylinders.banks_count;
}

STATIC_INLINE void calcdata_invalidate(ecu_core_ctx_t *ctx)
{
  ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_core_runtime_value_ctx_t *internal;
  ecu_core_runtime_value_ctx_t *final;
  ecu_runtime_param_index_t count;

  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    internal = global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[ECU_CALCDATA_TYPE_BANK][b].params[ECU_COMMON_READ];
    final = global->parameters.calcdata[ECU_CALCDATA_TYPE_BANK][b].params[ECU_COMMON_READ];
    count = global->parameters.calcdata[ECU_CALCDATA_TYPE_BANK][b].count[ECU_COMMON_READ];

    for(ecu_runtime_param_index_t p = 0; p < count; p++) {
      internal[p].valid = false;
      final[p].valid = false;
    }
  }

  core_calcdata_proc_input_interp_invalidate(ctx);
  core_calcdata_proc_output_invalidate(ctx);
}

STATIC_INLINE void calcdata_process(ecu_core_ctx_t *ctx)
{
  const ecu_core_calcdata_plan_t *plan = &ctx->calcdata->plan;
  uint32_t node;

  core_calcdata_inputs_sensors_process(ctx);

  for(uint32_t i = 0; i < plan->count; i++) {
    node = plan->nodes[i];
    if(node < CALCDATA_NODE_TABLE_FIRST) {
      core_calcdata_inputs_process(ctx, node);
    } else if(node < CALCDATA_NODE_RUNUP) {
      (void)core_calcdata_proc_calc_output(ctx, node - CALCDATA_NODE_TABLE_FIRST, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
    } else if(node == CALCDATA_NODE_RUNUP) {
      calcdata_inputs_calc_runup_flag(ctx);
    } else {
      core_calcdata_outputs_process(ctx, node);
    }
  }

  core_calcdata_history_commit(ctx);
}

STATIC_INLINE void calcdata_inputs_read(ecu_core_ctx_t *ctx)
{
  calcdata_inputs_read_internal(ctx);

  calcdata_virtual_read(ctx);
}

STATIC_INLINE void calcdata_inputs_write(ecu_core_ctx_t *ctx)
{
  calcdata_virtual_write(ctx);

  calcdata_inputs_write_internal(ctx);
}

STATIC_INLINE void calcdata_inputs_read_internal(ecu_core_ctx_t *ctx)
{
  core_calcdata_sensors_read(ctx);
  core_calcdata_devices_read(ctx);
  core_calcdata_modules_read(ctx);
  core_calcdata_timings_read(ctx);
}

STATIC_INLINE void calcdata_inputs_write_internal(ecu_core_ctx_t *ctx)
{
  core_calcdata_devices_write(ctx);
  core_calcdata_modules_write(ctx);
  core_calcdata_timings_write(ctx);
}
