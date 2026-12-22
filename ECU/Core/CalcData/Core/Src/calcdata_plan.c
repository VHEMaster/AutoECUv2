/*
 * calcdata_plan.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_plan.h"
#include "calcdata_tables.h"
#include "calcdata_flags.h"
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
  const ecu_config_calcdata_t *config = &ctx->calibration->calcdata;

  memset(&ctx->runtime.banked.misc, 0, sizeof(ctx->runtime.banked.misc));
  memset(&ctx->runtime.banked.source, 0, sizeof(ctx->runtime.banked.source));
  ctx->runtime.global.misc.injection_startup_revs_counter = 0;
  ctx->runtime.global.misc.injection_revs_counter = 0;
  error_t err = calcdata_tables_reset(ctx->calibration);
  if(err != E_OK) {
    scheduler.plan.count = 0;
    scheduler.diagnostic.error = err;
    return err;
  }
  return calcdata_scheduler_build(ctx, &scheduler, roots, config->processing_flags.disable_engine ? 0 : ITEMSOF(roots));
}

void calcdata_plan_process(ecu_core_ctx_t *ctx)
{
  const ecu_config_calcdata_processing_flags_t *processing = &ctx->calibration->calcdata.processing_flags;

  if(processing->disable_engine) {
    calcdata_virtual_read_calcdata(ctx, false);
    calcdata_flags_update(ctx);
    ctx->runtime.global.misc.calc_tick_last = time_now_us();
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
  calcdata_scheduler_commit(&scheduler);
}
