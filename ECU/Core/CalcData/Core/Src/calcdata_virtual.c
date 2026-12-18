/*
 * calcdata_virtual.c
 *
 *  Created on: Nov 3, 2025
 *      Author: VHEMaster
 */

#include "config_global.h"
#include "calcdata_virtual.h"


STATIC_INLINE void calcdata_virtual_select_sources(
    const ecu_core_runtime_value_ctx_t **primary, const ecu_core_runtime_value_ctx_t **secondary,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal,
    ecu_config_calcdata_source_policy_t policy)
{
  switch(policy) {
    case CALCDATA_SOURCE_INTERNAL_ONLY:
      *primary = internal;
      *secondary = NULL;
      break;
    case CALCDATA_SOURCE_EXTERNAL_ONLY:
      *primary = external;
      *secondary = NULL;
      break;
    case CALCDATA_SOURCE_INTERNAL_PREFERRED:
      *primary = internal;
      *secondary = external;
      break;
    default:
      *primary = external;
      *secondary = internal;
      break;
  }
}

STATIC_INLINE const ecu_core_runtime_value_ctx_t *calcdata_virtual_select_value(
    const ecu_core_runtime_value_ctx_t *diag, const ecu_core_runtime_value_ctx_t *primary,
    const ecu_core_runtime_value_ctx_t *secondary, ecu_runtime_param_index_t param)
{
  if(diag[param].valid) {
    return &diag[param];
  }
  if(primary[param].valid || secondary == NULL) {
    return &primary[param];
  }
  if(secondary[param].valid) {
    return &secondary[param];
  }
  return NULL;
}

static void calcdata_virtual_read_parameters(ecu_core_runtime_value_ctx_t *dest,
    ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal,
    ecu_runtime_param_index_t count, bool mirror, ecu_config_calcdata_source_policy_t policy)
{
  const ecu_core_runtime_value_ctx_t *value;
  const ecu_core_runtime_value_ctx_t *primary, *secondary;

  calcdata_virtual_select_sources(&primary, &secondary, external, internal, policy);

  for(ecu_runtime_param_index_t p = 0; p < count; p++) {
    if(simulated[p].valid) {
      dest[p].value = simulated[p].value;
      dest[p].valid = simulated[p].valid;
    } else if((value = calcdata_virtual_select_value(diag, primary, secondary, p)) != NULL) {
      dest[p].value = value->value;
      dest[p].valid = value->valid;
      if(mirror) {
        simulated[p].value = value->value;
      }
    } else {
      dest[p].valid = false;
    }
  }
}

#define CALCDATA_VIRTUAL_READ(ctx, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global; \
  for(ecu_##typelowercase##_##instlowercase##_t i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_READ_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    calcdata_virtual_read_parameters( \
        global->parameters.typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_READ_PARAM_MAX, true, \
        ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_##TYPEUPPERCASE][ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i][ECU_COMMON_READ]); \
  } \
}

static void calcdata_virtual_write_parameters(ecu_core_runtime_value_ctx_t *dest,
    ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal,
    ecu_runtime_param_index_t count, ecu_config_calcdata_source_policy_t policy)
{
  const ecu_core_runtime_value_ctx_t *value;
  const ecu_core_runtime_value_ctx_t *primary, *secondary;

  calcdata_virtual_select_sources(&primary, &secondary, external, internal, policy);

  for(ecu_runtime_param_index_t p = 0; p < count; p++) {
    if(simulated[p].valid) {
      dest[p].value = simulated[p].value;
      dest[p].valid = simulated[p].valid;
    } else if((value = calcdata_virtual_select_value(diag, primary, secondary, p)) != NULL) {
      dest[p].value = value->value;
      dest[p].valid = value->valid;
      simulated[p].value = value->value;
    } else {
      dest[p].valid = false;
    }
  }
}

#define CALCDATA_VIRTUAL_WRITE(ctx, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global; \
  for(ecu_##typelowercase##_##instlowercase##_t i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    calcdata_virtual_write_parameters( \
        global->parameters.typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX, \
        ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_##TYPEUPPERCASE][ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i][ECU_COMMON_WRITE]); \
  } \
}

static void calcdata_virtual_read_sensors(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_devices(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_modules(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_timings(ecu_core_ctx_t *ctx);

static void calcdata_virtual_write_devices(ecu_core_ctx_t *ctx);
static void calcdata_virtual_write_modules(ecu_core_ctx_t *ctx);
static void calcdata_virtual_write_timings(ecu_core_ctx_t *ctx);

STATIC_INLINE uintptr_t calcdata_virtual_get_instance_offset(ecu_calcdata_type_t type, uint32_t instance)
{
  return offsetof(ecu_core_runtime_global_parameters_ctx_t, calcdata) +
      (type * ECU_ENTITY_INSTANCE_MAX + instance) * sizeof(ecu_core_runtime_global_instance_parameters_ctx_t);
}

STATIC_INLINE ecu_core_runtime_value_ctx_t *calcdata_virtual_get_parameter(
    const ecu_core_runtime_global_parameters_ctx_t *parameters, uintptr_t offset, ecu_runtime_param_index_t param)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *instance =
      (const ecu_core_runtime_global_instance_parameters_ctx_t *)((const uint8_t *)parameters + offset);

  return &instance->params[ECU_COMMON_READ][param];
}

STATIC_INLINE const ecu_core_runtime_value_ctx_t *calcdata_virtual_get_override(const ecu_core_runtime_global_ctx_t *global,
    uintptr_t offset, ecu_runtime_param_index_t param, const ecu_core_runtime_value_ctx_t *fallback,
    ecu_config_calcdata_source_policy_t policy)
{
  const ecu_core_runtime_value_ctx_t *value;

  value = calcdata_virtual_get_parameter(&global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED], offset, param);
  if(value->valid) {
    return value;
  }

  value = calcdata_virtual_get_parameter(&global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG], offset, param);
  if(value->valid) {
    return value;
  }

  if(policy == CALCDATA_SOURCE_INTERNAL_ONLY ||
      (policy == CALCDATA_SOURCE_INTERNAL_PREFERRED && fallback != NULL && fallback->valid)) {
    return fallback;
  }

  value = calcdata_virtual_get_parameter(&global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL], offset, param);
  if(value->valid || policy == CALCDATA_SOURCE_EXTERNAL_ONLY) {
    return value;
  }

  return fallback;
}

bool calcdata_virtual_is_overridden(const ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param)
{
  uintptr_t offset = calcdata_virtual_get_instance_offset(type, instance);

  const ecu_core_runtime_value_ctx_t *internal = calcdata_virtual_get_parameter(
      &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL], offset, param);
  ecu_config_calcdata_source_policy_t policy = ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_CALCDATA][type][instance][ECU_COMMON_READ];
  const ecu_core_runtime_value_ctx_t *selected = calcdata_virtual_get_override(&ctx->runtime.global, offset, param, internal, policy);

  return selected != internal;
}

const ecu_core_runtime_value_ctx_t *calcdata_virtual_publish(ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param,
    const ecu_core_runtime_value_ctx_t *value)
{
  ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  uintptr_t offset = calcdata_virtual_get_instance_offset(type, instance);
  ecu_core_runtime_value_ctx_t *internal = calcdata_virtual_get_parameter(&global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL], offset, param);
  ecu_core_runtime_value_ctx_t *final = calcdata_virtual_get_parameter(&global->parameters, offset, param);

  if(value != NULL) {
    *internal = *value;
  } else {
    internal->valid = false;
  }

  *final = *calcdata_virtual_get_override(global, offset, param, internal,
      ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_CALCDATA][type][instance][ECU_COMMON_READ]);

  return final;
}

void calcdata_virtual_read(ecu_core_ctx_t *ctx)
{
  calcdata_virtual_read_sensors(ctx);
  calcdata_virtual_read_devices(ctx);
  calcdata_virtual_read_modules(ctx);
  calcdata_virtual_read_timings(ctx);
}

void calcdata_virtual_read_calcdata(ecu_core_ctx_t *ctx, bool banks_only)
{
  ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_core_runtime_global_instance_parameters_ctx_t *dest;
  ecu_core_runtime_global_instance_parameters_ctx_t *internal;

  for(ecu_calcdata_type_t t = 0; t < ECU_CALCDATA_TYPE_MAX; t++) {
    CONTINUE_IF(banks_only && t != ECU_CALCDATA_TYPE_BANK);
    for(uint32_t i = 0; i < ECU_ENTITY_INSTANCE_MAX; i++) {
      dest = &global->parameters.calcdata[t][i];
      internal = &global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[t][i];
      for(ecu_runtime_param_index_t p = 0; p < dest->count[ECU_COMMON_READ]; p++) {
        internal->params[ECU_COMMON_READ][p].valid = false;
      }
      calcdata_virtual_read_parameters(dest->params[ECU_COMMON_READ],
          global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].calcdata[t][i].params[ECU_COMMON_READ],
          global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].calcdata[t][i].params[ECU_COMMON_READ],
          global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].calcdata[t][i].params[ECU_COMMON_READ],
          internal->params[ECU_COMMON_READ], dest->count[ECU_COMMON_READ], false,
          ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_CALCDATA][t][i][ECU_COMMON_READ]);
    }
  }
}

#define CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  ecu_core_runtime_global_parameters_ctx_t *internal = \
      &(ctx)->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]; \
  for(ecu_##typelowercase##_##instlowercase##_t i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    ecu_core_runtime_value_ctx_t *params = internal->typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE]; \
    for(ecu_runtime_param_index_t p = 0; p < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX; p++) { \
      params[p].valid = false; \
    } \
  } \
}

void calcdata_virtual_prepare_write(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, DEVICE, device, STEPPER, stepper);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, INDICATION, indication);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, MODULE, module, GENERAL_OUTPUT, general_output);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(ctx, TIMING, timing, CYBALANCE, cybalance);
}

void calcdata_virtual_write(ecu_core_ctx_t *ctx)
{
  calcdata_virtual_write_timings(ctx);
  calcdata_virtual_write_modules(ctx);
  calcdata_virtual_write_devices(ctx);
}

static void calcdata_virtual_read_sensors(ecu_core_ctx_t *ctx)
{
  error_t err;
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  const ecu_core_runtime_global_instance_parameters_ctx_t *param_ctx_dst;
  ecu_config_common_entity_type_t type_max;
  ecu_config_common_entity_instance_t instance_max;

  do {
    err = ecu_config_common_get_entity_type_max(ECU_COMMON_ENTITY_SENSOR, &type_max);
    BREAK_IF(err != E_OK);

    for(ecu_config_common_entity_type_t t = 0; t < type_max; t++) {
      err = ecu_config_common_get_entity_type_instance_max(ECU_COMMON_ENTITY_SENSOR, t, &instance_max);
      BREAK_IF(err != E_OK);
      for(ecu_config_common_entity_instance_t i = 0; i < instance_max; i++) {
        param_ctx_dst = &global->parameters.sensors[t][i];
        calcdata_virtual_read_parameters(
            param_ctx_dst->params[ECU_COMMON_READ],
            global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].sensors[t][i].params[ECU_COMMON_READ],
            global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].sensors[t][i].params[ECU_COMMON_READ],
            global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].sensors[t][i].params[ECU_COMMON_READ],
            global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].sensors[t][i].params[ECU_COMMON_READ],
            param_ctx_dst->count[ECU_COMMON_READ], false,
            ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_SENSOR][t][i][ECU_COMMON_READ]);
      }
    }
  } while(0);
}

static void calcdata_virtual_read_devices(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_READ(ctx, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_READ(ctx, DEVICE, device, STEPPER, stepper);
}

static void calcdata_virtual_read_modules(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, INDICATION, indication);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_READ(ctx, MODULE, module, GENERAL_OUTPUT, general_output);
}

static void calcdata_virtual_read_timings(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, CYBALANCE, cybalance);
}

static void calcdata_virtual_write_devices(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_WRITE(ctx, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_WRITE(ctx, DEVICE, device, STEPPER, stepper);
}

static void calcdata_virtual_write_modules(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, INDICATION, indication);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_WRITE(ctx, MODULE, module, GENERAL_OUTPUT, general_output);
}

static void calcdata_virtual_write_timings(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, CYBALANCE, cybalance);
}
