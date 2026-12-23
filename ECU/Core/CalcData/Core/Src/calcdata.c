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
#include "calcdata_virtual.h"

#include "calcdata_plan.h"
#include "calcdata_simulation.h"

static void calcdata_prepare(ecu_core_ctx_t *ctx);
static void calcdata_inputs_read(ecu_core_ctx_t *ctx);
static void calcdata_inputs_write(ecu_core_ctx_t *ctx);
static void calcdata_inputs_read_internal(ecu_core_ctx_t *ctx);
static void calcdata_inputs_write_internal(ecu_core_ctx_t *ctx);

TIME_MSMT_TYPE time_calcdata = {0};

error_t core_calcdata_init(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
  } while(0);

  return err;
}

void core_calcdata_loop_slow(ecu_core_ctx_t *ctx)
{
  const ecu_core_calcdata_scheduler_t *plan;

  if(calcdata_plan_get(&plan) != E_OK || plan->plan.items == NULL) {
    return;
  }

  ecu_config_common_external_read();
  core_calcdata_simulation(ctx);

  TIME_MSMT_START(&time_calcdata);

  calcdata_prepare(ctx);
  ctx->runtime.global.misc.calc_tick = time_now_us();

  calcdata_inputs_read(ctx);
  calcdata_virtual_prepare_write(ctx);

  calcdata_plan_process(ctx);
  calcdata_inputs_write(ctx);
  calcdata_plan_commit();

  TIME_MSMT_STOP(&time_calcdata);
}

STATIC_INLINE void calcdata_prepare(ecu_core_ctx_t *ctx)
{
  ctx->runtime.global.cylinders_count = ctx->calibration->cylinders.cylinders_count;
  ctx->runtime.global.banks_count = ctx->calibration->cylinders.banks_count;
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
