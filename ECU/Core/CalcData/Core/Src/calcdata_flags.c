/*
 * calcdata_flags.c
 *
 *  Created on: 1 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "calcdata_flags.h"
#include "powermoding.h"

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

}
