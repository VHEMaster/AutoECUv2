/*
 * calcdata_banked.c
 *
 *  Created on: Jun 2, 2025
 *      Author: VHEMaster
 */

#include "calcdata_banked.h"
#include "config_global.h"

#define CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance) &ctx->runtime.global.parameters.typelower##s[ECU_##TYPEUPPER##_TYPE_##TYPE][instance]

#define CORE_CALCDATA_BANKED_APPLY_GLOBAL(TYPEUPPER, typelower, ROLE, role, TYPE, type) \
  for(ecu_config_io_##role##_t i = 0; i < ECU_CONFIG_IO_##ROLE##_MAX; i++) { \
    ecu_##typelower##_##type##_t instance = ctx->engine_config->calibration.io.banked.global.typelower##_##role[i]; \
    if(instance < ECU_##TYPEUPPER##_##TYPE##_MAX) { \
      ctx->runtime.banked.raw.global.typelower##s_##role[i] = CORE_CALCDATA_GET_VALUE_PTR(TYPEUPPER, typelower, TYPE, instance); \
    } else { \
      ctx->runtime.banked.raw.global.typelower##s_##role[i] = NULL; \
    } \
  }

#define CORE_CALCDATA_BANKED_APPLY_BANKED(TYPEUPPER, typelower, ROLE, role, TYPE, type) \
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
  }

static void core_calcdata_banked_apply_sensors(ecu_core_ctx_t *ctx);
static void core_calcdata_banked_apply_devices(ecu_core_ctx_t *ctx);
static void core_calcdata_banked_apply_modules(ecu_core_ctx_t *ctx);

void core_calcdata_banked_apply(ecu_core_ctx_t *ctx)
{
  core_calcdata_banked_apply_sensors(ctx);
  core_calcdata_banked_apply_devices(ctx);
  core_calcdata_banked_apply_modules(ctx);
}

STATIC_INLINE void core_calcdata_banked_apply_sensors(ecu_core_ctx_t *ctx)
{
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, APS, aps, APS, aps);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, CKP, ckp, CKP, ckp);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, ECT, ect, TEMPERATURE, temperature);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, OPS, ops, PRESSURE, pressure);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, OTS, ots, TEMPERATURE, temperature);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(SENSOR, sensor, VSS, vss, VSS, vss);

  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, CMP, cmp, CMP, cmp);
  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, EGT, egt, EGT, egt);
  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, IAT, iat, TEMPERATURE, temperature);
  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, MAF, maf, MAF, maf);
  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, MAP, map, PRESSURE, pressure);
  CORE_CALCDATA_BANKED_APPLY_BANKED(SENSOR, sensor, TPS, tps, TPS, tps);
}

STATIC_INLINE void core_calcdata_banked_apply_devices(ecu_core_ctx_t *ctx)
{
  CORE_CALCDATA_BANKED_APPLY_BANKED(DEVICE, device, STEPPER, stepper, STEPPER, stepper);
  CORE_CALCDATA_BANKED_APPLY_BANKED(DEVICE, device, WBO2, wbo2, WBO2, wbo2);
}

STATIC_INLINE void core_calcdata_banked_apply_modules(ecu_core_ctx_t *ctx)
{
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(MODULE, module, COOLINGFAN, coolingfan, COOLINGFAN, coolingfan);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(MODULE, module, IGNPOWER, ignpower, IGNPOWER, ignpower);
  CORE_CALCDATA_BANKED_APPLY_GLOBAL(MODULE, module, INDICATION, indication, INDICATION, indication);

  CORE_CALCDATA_BANKED_APPLY_BANKED(MODULE, module, ETC, etc, ETC, etc);
  CORE_CALCDATA_BANKED_APPLY_BANKED(MODULE, module, VVT, vvt, VVT, vvt);
  CORE_CALCDATA_BANKED_APPLY_BANKED(MODULE, module, WGCV, wgcv, WGCV, wgcv);
}
