/*
 * calcdata_banked.c
 *
 *  Created on: Jun 2, 2025
 *      Author: VHEMaster
 */

#include "calcdata_banked.h"
#include "config_global.h"

#define CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance) &ctx->runtime.global.parameters.typelower##s[ECU_##TYPEUPPER##_TYPE_##TYPE][instance]

#define CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(TYPEUPPER, typelower, ROLE, role, TYPE, type) \
  static void core_calcdata_banked_apply_global_##typelower##_##role(ecu_core_ctx_t *ctx) \
  { \
    for(ecu_config_io_##role##_t i = 0; i < ECU_CONFIG_IO_##ROLE##_MAX; i++) { \
      ecu_##typelower##_##type##_t instance = ctx->engine_config->calibration.io.banked.global.typelower##_##role[i]; \
      if(instance < ECU_##TYPEUPPER##_##TYPE##_MAX) { \
        ctx->runtime.banked.raw.global.typelower##s_##role[i] = CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance); \
      } else { \
        ctx->runtime.banked.raw.global.typelower##s_##role[i] = NULL; \
      } \
    } \
  }

#define CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(TYPEUPPER, typelower, ROLE, role, TYPE, type) \
  static void core_calcdata_banked_apply_banked_##typelower##_##role(ecu_core_ctx_t *ctx) \
  { \
    for(ecu_config_io_##role##_t i = 0; i < ECU_CONFIG_IO_##ROLE##_MAX; i++) { \
      ecu_##typelower##_##type##_t instance = ctx->engine_config->calibration.io.banked.global.common.typelower##_##role[i]; \
      if(instance >= ECU_##TYPEUPPER##_##TYPE##_MAX) { \
        for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) { \
          instance = ctx->engine_config->calibration.io.banked.banks[b].common.typelower##_##role[i]; \
          if(instance < ECU_##TYPEUPPER##_##TYPE##_MAX) { \
            ctx->runtime.banked.raw.banks[b].typelower##s_##role[i] = CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance); \
          } else { \
            ctx->runtime.banked.raw.banks[b].typelower##s_##role[i] = NULL; \
          } \
        } \
      } else { \
        for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) { \
          ctx->runtime.banked.raw.banks[b].typelower##s_##role[i] = CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance); \
        } \
      } \
    } \
  }


#define CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(typelower, role) \
  core_calcdata_banked_apply_global_##typelower##_##role

#define CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(typelower, role) \
  core_calcdata_banked_apply_banked_##typelower##_##role

typedef void (*core_calcdata_banked_apply_func_t)(ecu_core_ctx_t *ctx);

CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, APS, aps, APS, aps);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, CKP, ckp, CKP, ckp);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, ECT, ect, TEMPERATURE, temperature);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, OPS, ops, PRESSURE, pressure);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, OTS, ots, TEMPERATURE, temperature);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, VSS, vss, VSS, vss);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(SENSOR, sensor, BPS, bps, PRESSURE, pressure);

CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, CMP, cmp, CMP, cmp);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, EGT, egt, EGT, egt);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, IAT, iat, TEMPERATURE, temperature);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, MAF, maf, MAF, maf);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, MAP, map, PRESSURE, pressure);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, TPS, tps, TPS, tps);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, FPS, fps, PRESSURE, pressure);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(SENSOR, sensor, FTS, fts, TEMPERATURE, temperature);

CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(DEVICE, device, STEPPER, stepper, STEPPER, stepper);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(DEVICE, device, WBO2, wbo2, WBO2, wbo2);

CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(MODULE, module, COOLINGFAN, coolingfan, COOLINGFAN, coolingfan);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(MODULE, module, IGNPOWER, ignpower, IGNPOWER, ignpower);
CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARE(MODULE, module, INDICATION, indication, INDICATION, indication);

CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(MODULE, module, ETC, etc, ETC, etc);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(MODULE, module, VVT, vvt, VVT, vvt);
CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARE(MODULE, module, WGCV, wgcv, WGCV, wgcv);

static const core_calcdata_banked_apply_func_t core_calcdata_banked_apply_funcs[] = {
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, aps),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, ckp),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, ect),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, ops),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, ots),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, vss),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(sensor, bps),

    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, cmp),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, egt),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, iat),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, maf),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, map),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, tps),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, fps),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(sensor, fts),

    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(device, stepper),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(device, wbo2),

    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(module, coolingfan),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(module, ignpower),
    CORE_CALCDATA_BANKED_APPLY_GLOBAL_DECLARATION(module, indication),

    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(module, etc),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(module, vvt),
    CORE_CALCDATA_BANKED_APPLY_BANKED_DECLARATION(module, wgcv),
};

void core_calcdata_banked_apply(ecu_core_ctx_t *ctx)
{
  const uint32_t count = ITEMSOF(core_calcdata_banked_apply_funcs);
  uint32_t index = ctx->runtime.banked.banked_io_process_index;

  if(ctx->runtime.banked.banked_initialized == true) {
    core_calcdata_banked_apply_funcs[index](ctx);

    if(++index >= count) {
      index = 0;
    }
  } else {
    for(uint32_t i = 0; i < count; i++) {
      core_calcdata_banked_apply_funcs[i](ctx);
    }
    index = 0;
    ctx->runtime.banked.banked_initialized = true;
  }

  ctx->runtime.banked.banked_io_process_index = index;
}
