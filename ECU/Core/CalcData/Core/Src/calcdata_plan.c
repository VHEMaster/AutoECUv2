/*
 * calcdata_plan.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_plan.h"
#include "calcdata_tables.h"
#include "calcdata_banked.h"
#include "config_global.h"
#include "config_common.h"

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

static error_t calcdata_plan_register(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    err = calcdata_nodes_register(&scheduler.registry, node_getters, ITEMSOF(node_getters),
        &ctx->calibration->cylinders);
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

error_t calcdata_plan_configure(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_core_runtime_global_instance_parameters_ctx_t *internal;
  ecu_core_runtime_global_instance_parameters_ctx_t *final;

  memset(&scheduler, 0, sizeof(scheduler));
  do {
    BREAK_IF_ACTION(ctx == NULL || ctx->calibration == NULL, err = E_PARAM);
    err = calcdata_tables_reset(ctx->calibration);
    BREAK_IF(err != E_OK);

    err = calcdata_plan_register(ctx);
    BREAK_IF(err != E_OK);

    ecu_config_common_io_apply(ctx);
    err = calcdata_scheduler_build(ctx, &scheduler);
    BREAK_IF(err != E_OK);

    for(ecu_calcdata_type_t type = 0; type < ECU_CALCDATA_TYPE_MAX; type++) {
      for(uint32_t j = 0; j < ECU_ENTITY_INSTANCE_MAX; j++) {
        internal = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[type][j];
        final = &ctx->runtime.global.parameters.calcdata[type][j];
        for(uint32_t i = 0; i < final->count[ECU_COMMON_READ]; i++) {
          internal->params[ECU_COMMON_READ][i].valid = false;
          final->params[ECU_COMMON_READ][i].valid = false;
        }
      }
    }
    ctx->runtime.banked.banked_initialized = false;
    core_calcdata_banked_apply(ctx);
    memset(&ctx->runtime.banked.source, 0, sizeof(ctx->runtime.banked.source));
    calcdata_virtual_prepare_write(ctx);
    memset(&ctx->runtime.state, 0, sizeof(ctx->runtime.state));
    ctx->runtime.state.global.calc_tick_last = time_now_us();
  } while(0);

  scheduler.diagnostic.error = err;
  return err;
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
