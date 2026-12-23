/*
 * calcdata_engine_internal.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_INTERNAL_H_
#define CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_INTERNAL_H_

#include "config_global.h"

STATIC_INLINE float engine_internal(const ecu_core_ctx_t *ctx, ecu_calcdata_global_read_params_t parameter)
{
  return ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ][parameter].value;
}

#endif /* CORE_CALCDATA_ENGINESTATE_INC_CALCDATA_ENGINE_INTERNAL_H_ */
