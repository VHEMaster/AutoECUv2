/*
 * calcdata_flags.c
 *
 *  Created on: 1 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "calcdata_flags.h"

void calcdata_flags_update(ecu_core_ctx_t *ctx)
{
    const ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];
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

    ctx->runtime.global.misc.runned_time_overall = params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL].valid ?
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL].value : 0.0f;

    ctx->runtime.global.misc.running_time_current = params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT].valid ?
        params[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT].value : 0.0f;
}
