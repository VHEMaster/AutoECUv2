/*
 * calcdata_plan.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_plan.h"
#include "calcdata_tables.h"
#include "calcdata_flags.h"
#include "calcdata_banked.h"
#include "config_global.h"

extern const ecu_core_calcdata_node_t calcdata_node_sensors;
extern const ecu_core_calcdata_node_t calcdata_node_air;
extern const ecu_core_calcdata_node_t calcdata_node_engine_state;
extern const ecu_core_calcdata_node_t calcdata_node_etc;
extern const ecu_core_calcdata_node_t calcdata_node_stepper;
extern const ecu_core_calcdata_node_t calcdata_node_tps;
extern const ecu_core_calcdata_node_t calcdata_node_ignition;
extern const ecu_core_calcdata_node_t calcdata_node_knock_window;
extern const ecu_core_calcdata_node_t calcdata_node_injection;

static const ecu_core_calcdata_node_t * const roots[] = {
    &calcdata_node_sensors,
    &calcdata_node_tables,
    &calcdata_node_air,
    &calcdata_node_engine_state,
    &calcdata_node_etc,
    &calcdata_node_stepper,
    &calcdata_node_tps,
    &calcdata_node_ignition,
    &calcdata_node_knock_window,
    &calcdata_node_injection,
};

// Single CM7 engine. Reconfiguration requires a stopped slow loop.
static BSS_SECTION ecu_core_calcdata_scheduler_t scheduler;

const ecu_core_calcdata_scheduler_t *calcdata_plan_get(void)
{
  return &scheduler;
}

error_t calcdata_plan_configure(ecu_core_ctx_t *ctx)
{
  const ecu_config_calcdata_t *config;
  error_t err;

  scheduler.plan = (ecu_core_calcdata_execution_plan_t){0};
  memset(&scheduler.diagnostic, 0, sizeof(scheduler.diagnostic));
  RETURN_IF(ctx == NULL || ctx->calibration == NULL, E_PARAM);
  config = &ctx->calibration->calcdata;
  err = calcdata_tables_reset(ctx->calibration);
  if(err == E_OK) {
    err = calcdata_scheduler_build(ctx, &scheduler, roots, config->processing_flags.disable_engine ? 0 : ITEMSOF(roots));
  }
  scheduler.diagnostic.error = err;
  RETURN_IF(err != E_OK, err);

  // Clear inactive banks as well when a stopped engine changes its bank layout.
  for(ecu_bank_t bank = 0; bank < ECU_BANK_MAX; bank++) {
    ecu_core_runtime_global_instance_parameters_ctx_t *internal = &ctx->runtime.global
        .parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[ECU_CALCDATA_TYPE_BANK][bank];
    ecu_core_runtime_global_instance_parameters_ctx_t *final = &ctx->runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][bank];

    for(uint32_t i = 0; i < final->count[ECU_COMMON_READ]; i++) {
      internal->params[ECU_COMMON_READ][i].valid = false;
      final->params[ECU_COMMON_READ][i].valid = false;
    }
  }
  ctx->runtime.banked.banked_initialized = false;
  core_calcdata_banked_apply(ctx);
  memset(&ctx->runtime.banked.misc, 0, sizeof(ctx->runtime.banked.misc));
  memset(&ctx->runtime.banked.source, 0, sizeof(ctx->runtime.banked.source));
  ctx->runtime.global.misc.injection_startup_revs_counter = 0;
  ctx->runtime.global.misc.injection_revs_counter = 0;
  ctx->runtime.global.misc.calc_tick_last = time_now_us();
  return E_OK;
}

void calcdata_plan_process(ecu_core_ctx_t *ctx)
{
  const ecu_config_calcdata_processing_flags_t *processing = &ctx->calibration->calcdata.processing_flags;

  if(scheduler.plan.items == NULL) {
    return;
  }
  if(processing->disable_engine) {
    calcdata_virtual_read_calcdata(ctx, false);
    calcdata_flags_update(ctx);
    ctx->runtime.global.misc.calc_tick_last = ctx->runtime.global.misc.calc_tick;
  } else {
    calcdata_tables_begin();
    for(uint32_t i = 0; i < scheduler.virtual_count; i++) {
      ecu_config_parameter_id_t id = scheduler.virtual_outputs[i];
      (void)calcdata_virtual_publish(ctx, id.bitfield.type, id.bitfield.instance, id.bitfield.parameter, NULL);
    }
    calcdata_scheduler_execute(ctx, &scheduler.plan);
  }
}

void calcdata_plan_commit(void)
{
  if(scheduler.plan.items != NULL) {
    calcdata_scheduler_commit(&scheduler);
  }
}
