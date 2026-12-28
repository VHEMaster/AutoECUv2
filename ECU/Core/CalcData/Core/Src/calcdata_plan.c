/*
 * calcdata_plan.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_plan.h"
#include "calcdata_tables.h"
#include "calcdata_banked.h"
#include "calcdata_timings.h"
#include "config_global.h"
#include "config_common.h"
#include "calibration_memory.h"

#include "Air/calcdata_air.h"
#include "EngineState/calcdata_engine_state.h"
#include "Sensors/calcdata_sensors.h"
#include "Injection/calcdata_injection.h"
#include "ETC/calcdata_etc.h"
#include "Stepper/calcdata_stepper.h"
#include "TPS/calcdata_tps.h"
#include "KnockWindow/calcdata_knock_window.h"
#include "Ignition/calcdata_ignition.h"

static const ecu_core_calcdata_node_get_func_t node_getters[] = {
    calcdata_sensors_get_node,
    calcdata_air_get_node,
    calcdata_engine_state_get_node,
    calcdata_etc_get_node,
    calcdata_stepper_get_node,
    calcdata_tps_get_node,
    calcdata_ignition_get_node,
    calcdata_knock_window_get_node,
    calcdata_injection_get_node,
    calcdata_tables_get_node,
};

static BSS_SECTION ecu_core_calcdata_scheduler_t scheduler;
static BSS_SECTION ecu_config_cylinders_t requested;
static BSS_SECTION uint32_t plan_write_count;

static error_t calcdata_plan_register(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    err = calcdata_nodes_register(&scheduler.registry, node_getters, ITEMSOF(node_getters),
        ctx->plan_topology);
    scheduler.diagnostic.location = scheduler.registry.current;
    scheduler.diagnostic.required = scheduler.registry.required;
    scheduler.diagnostic.capacity = scheduler.registry.capacity;
  } while(0);

  return err;
}

bool calcdata_plan_is_ready(void)
{
  return scheduler.plan.items != NULL;
}

error_t calcdata_plan_get_diagnostic(const ecu_core_calcdata_diagnostic_t **diagnostic)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(diagnostic == NULL, err = E_PARAM);
    *diagnostic = &scheduler.diagnostic;
  } while(0);

  return err;
}

static error_t calcdata_plan_build(ecu_core_ctx_t *ctx, const ecu_config_cylinders_t *topology)
{
  error_t err;
  uint32_t prim;

  // A failed plan may depend on calibration outside the cylinder setup.
  plan_write_count = ecu_calibration_memory_get_write_count();
  requested = *topology;
  ctx->plan_topology = topology;
  memset(&scheduler, 0, sizeof(scheduler));
  ecu_config_common_invalidate();
  if(ctx->initialized) {
    core_calcdata_timings_invalidate(ctx);
  }
  memset(&ctx->runtime.state, 0, sizeof(ctx->runtime.state));
  memset(&ctx->runtime.banked, 0, sizeof(ctx->runtime.banked));

  do {
    err = calcdata_tables_reset(ctx->calibration, topology->banks_count);
    BREAK_IF(err != E_OK);

    err = calcdata_plan_register(ctx);
    BREAK_IF(err != E_OK);

    ecu_config_common_io_apply(ctx);
    err = calcdata_scheduler_build(ctx, &scheduler);
    BREAK_IF(err != E_OK);

    core_calcdata_banked_apply(ctx);
    ctx->runtime.state.global.calc_tick_last = time_now_us();

    prim = EnterCritical();
    ctx->runtime.global.topology = *topology;
    ExitCritical(prim);
  } while(0);

  ctx->plan_topology = &ctx->runtime.global.topology;
  if(err != E_OK) {
    scheduler.plan.items = NULL;
    ecu_config_common_io_apply(ctx);
  }
  scheduler.diagnostic.error = err;
  return err;
}

error_t calcdata_plan_configure(ecu_core_ctx_t *ctx)
{
  ecu_config_cylinders_t topology;

  RETURN_IF(ctx == NULL || ctx->calibration == NULL, E_PARAM);
  topology = ctx->calibration->cylinders;

  return calcdata_plan_build(ctx, &topology);
}

void calcdata_plan_check_topology(ecu_core_ctx_t *ctx)
{
  const ecu_config_cylinders_t topology = ctx->calibration->cylinders;

  if(topology.banks_count != requested.banks_count || topology.cylinders_count != requested.cylinders_count ||
      memcmp(&topology.setup, &requested.setup, sizeof(topology.setup)) != 0 ||
      (!calcdata_plan_is_ready() && plan_write_count != ecu_calibration_memory_get_write_count())) {
    (void)calcdata_plan_build(ctx, &topology);
  }
}

void calcdata_plan_process(ecu_core_ctx_t *ctx)
{
  calcdata_tables_begin();
  calcdata_scheduler_execute(ctx, &scheduler.plan);
}

void calcdata_plan_commit(void)
{
  calcdata_scheduler_commit(&scheduler);
}
