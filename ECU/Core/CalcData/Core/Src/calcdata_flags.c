/*
 * calcdata_flags.c
 *
 *  Created on: 1 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "calcdata_flags.h"
#include "powermoding.h"
#include "config_ignpower.h"

static void calcdata_flags_powermoding_update(ecu_core_ctx_t *ctx);

void calcdata_flags_update(ecu_core_ctx_t *ctx)
{
    const ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];

    ctx->runtime.global.misc.rotates_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.rundown_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.runup_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.pos_idle_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.rpm_idle_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.idle_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.econ_idle_flag = params[ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG].valid &&
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;

    ctx->runtime.global.misc.runned_time_overall = ecu_get_value_safe(&params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL], 0.0f);

    ctx->runtime.global.misc.running_time_current = ecu_get_value_safe(&params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT], 0.0f);

    if(ctx->runtime.global.misc.rotates_flag) {
      if(ctx->runtime.global.misc.runup_flag) {
        powermoding_set_state_flag(POWERMODING_STATE_FLAG_RUNNING);
        powermoding_clear_state_flag(POWERMODING_STATE_FLAG_CRANKING);
      } else {
        powermoding_set_state_flag(POWERMODING_STATE_FLAG_CRANKING);
        powermoding_clear_state_flag(POWERMODING_STATE_FLAG_RUNNING);
      }
    } else {
      powermoding_clear_state_flag(POWERMODING_STATE_FLAG_CRANKING | POWERMODING_STATE_FLAG_RUNNING);
    }

    calcdata_flags_powermoding_update(ctx);

}

static void calcdata_flags_powermoding_update(ecu_core_ctx_t *ctx)
{
  error_t err;
  bool shutdown_acquired;
  bool relay_output;
  ecu_core_runtime_value_ctx_t *params;
  ecu_module_ignpower_t instance;

  const ecu_config_engine_calibration_t *calibration;
  const ecu_core_runtime_global_instance_parameters_ctx_t *base;
  const ecu_module_ignpower_write_params_t param_index = ECU_MODULE_IGNPOWER_WRITE_PARAM_OUTPUT_OVERRIDE;

  do {
    BREAK_IF(ctx == NULL);

    calibration = ctx->calibration;
    BREAK_IF(calibration == NULL);

    instance = calibration->io.banked.global.module_ignpower[ECU_CONFIG_IO_IGNPOWER_PRIMARY];
    BREAK_IF(instance >= ECU_MODULE_IGNPOWER_MAX);

    err = powermoding_power_shutdown_acquired(&shutdown_acquired);
    BREAK_IF(err != E_OK);

    base = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].modules[ECU_MODULE_TYPE_IGNPOWER][instance];
    BREAK_IF(base == NULL);

    BREAK_IF(param_index >= base->count[ECU_COMMON_WRITE]);

    params = base->params[ECU_COMMON_WRITE];
    BREAK_IF(params == NULL);

    relay_output = !shutdown_acquired;

    params[param_index].value = relay_output;
    params[param_index].valid = true;

  } while(0);
}
