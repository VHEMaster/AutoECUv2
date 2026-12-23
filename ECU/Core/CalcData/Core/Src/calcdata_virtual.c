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

STATIC_INLINE error_t calcdata_virtual_select_value(
    const ecu_core_runtime_value_ctx_t *diag, const ecu_core_runtime_value_ctx_t *primary,
    const ecu_core_runtime_value_ctx_t *secondary, ecu_runtime_param_index_t param,
    const ecu_core_runtime_value_ctx_t **value)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(diag[param].valid, *value = &diag[param]);
    BREAK_IF_ACTION(primary[param].valid || secondary == NULL, *value = &primary[param]);
    BREAK_IF_ACTION(!secondary[param].valid, err = E_NOTRDY);
    *value = &secondary[param];
  } while(0);

  return err;
}

static void calcdata_virtual_read_parameters(ecu_core_runtime_value_ctx_t *dest,
    ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal,
    ecu_runtime_param_index_t count, bool mirror, ecu_config_calcdata_source_policy_t policy)
{
  const ecu_core_runtime_value_ctx_t *value;
  const ecu_core_runtime_value_ctx_t *primary, *secondary;
  ecu_runtime_param_index_t p;

  calcdata_virtual_select_sources(&primary, &secondary, external, internal, policy);

  for(p = 0; p < count; p++) {
    if(simulated[p].valid) {
      dest[p].value = simulated[p].value;
      dest[p].valid = simulated[p].valid;
    } else if(calcdata_virtual_select_value(diag, primary, secondary, p, &value) == E_OK) {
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

#define CALCDATA_VIRTUAL_READ(ctx, global, i, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  for(i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_READ_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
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
  ecu_runtime_param_index_t p;

  calcdata_virtual_select_sources(&primary, &secondary, external, internal, policy);

  for(p = 0; p < count; p++) {
    if(simulated[p].valid) {
      dest[p].value = simulated[p].value;
      dest[p].valid = simulated[p].valid;
    } else if(calcdata_virtual_select_value(diag, primary, secondary, p, &value) == E_OK) {
      dest[p].value = value->value;
      dest[p].valid = value->valid;
      simulated[p].value = value->value;
    } else {
      dest[p].valid = false;
    }
  }
}

#define CALCDATA_VIRTUAL_WRITE(ctx, global, i, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  for(i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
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

void calcdata_virtual_publish(ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param,
    const ecu_core_runtime_value_ctx_t *value)
{
  ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_core_runtime_global_parameters_ctx_t *sources = global->parameters_virtual;
  ecu_core_runtime_value_ctx_t *internal = sources[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .calcdata[type][instance].params[ECU_COMMON_READ];
  const ecu_core_runtime_value_ctx_t *external = sources[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL]
      .calcdata[type][instance].params[ECU_COMMON_READ];
  const ecu_core_runtime_value_ctx_t *diag = sources[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG]
      .calcdata[type][instance].params[ECU_COMMON_READ];
  const ecu_core_runtime_value_ctx_t *simulated = sources[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED]
      .calcdata[type][instance].params[ECU_COMMON_READ];
  ecu_core_runtime_value_ctx_t *final = global->parameters.calcdata[type][instance].params[ECU_COMMON_READ];
  const ecu_core_runtime_value_ctx_t *primary, *secondary, *selected;

  if(value != NULL) {
    internal[param] = *value;
  } else {
    internal[param].valid = false;
    internal[param].value = 0.0f;
  }

  calcdata_virtual_select_sources(&primary, &secondary, external, internal,
      ctx->calibration->calcdata.source_policies.instances[ECU_COMMON_ENTITY_CALCDATA][type][instance][ECU_COMMON_READ]);
  if(simulated[param].valid) {
    final[param] = simulated[param];
  } else if(calcdata_virtual_select_value(diag, primary, secondary, param, &selected) == E_OK) {
    final[param] = *selected;
  } else {
    final[param] = internal[param];
  }
}

void calcdata_virtual_read(ecu_core_ctx_t *ctx)
{
  calcdata_virtual_read_sensors(ctx);
  calcdata_virtual_read_devices(ctx);
  calcdata_virtual_read_modules(ctx);
  calcdata_virtual_read_timings(ctx);
}

#define CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  for(i = 0; ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX > 0 && i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    params = internal->typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE]; \
    for(p = 0; p < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX; p++) { \
      params[p].valid = false; \
    } \
  } \
}

void calcdata_virtual_prepare_write(ecu_core_ctx_t *ctx)
{
  ecu_core_runtime_global_parameters_ctx_t *internal = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL];
  ecu_core_runtime_value_ctx_t *params;
  ecu_config_common_entity_instance_t i;
  ecu_runtime_param_index_t p;

  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, DEVICE, device, STEPPER, stepper);

  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, MODULE, module, GENERAL_OUTPUT, general_output);

  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_INVALIDATE_WRITE(internal, params, i, p, TIMING, timing, CYBALANCE, cybalance);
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
  ecu_config_common_entity_type_t t;
  ecu_config_common_entity_instance_t i;

  do {
    err = ecu_config_common_get_entity_type_max(ECU_COMMON_ENTITY_SENSOR, &type_max);
    BREAK_IF(err != E_OK);

    for(t = 0; t < type_max; t++) {
      err = ecu_config_common_get_entity_type_instance_max(ECU_COMMON_ENTITY_SENSOR, t, &instance_max);
      BREAK_IF(err != E_OK);
      for(i = 0; i < instance_max; i++) {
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
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_READ(ctx, global, i, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_READ(ctx, global, i, DEVICE, device, STEPPER, stepper);
}

static void calcdata_virtual_read_modules(ecu_core_ctx_t *ctx)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_READ(ctx, global, i, MODULE, module, GENERAL_OUTPUT, general_output);
}

static void calcdata_virtual_read_timings(ecu_core_ctx_t *ctx)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_READ(ctx, global, i, TIMING, timing, BASE, base);
  CALCDATA_VIRTUAL_READ(ctx, global, i, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_READ(ctx, global, i, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_READ(ctx, global, i, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_READ(ctx, global, i, TIMING, timing, CYBALANCE, cybalance);
}

static void calcdata_virtual_write_devices(ecu_core_ctx_t *ctx)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_WRITE(ctx, global, i, DEVICE, device, WBO2, wbo2);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, DEVICE, device, STEPPER, stepper);
}

static void calcdata_virtual_write_modules(ecu_core_ctx_t *ctx)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, ETC, etc);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, VVT, vvt);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, COOLINGFAN, coolingfan);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, IGNPOWER, ignpower);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, WGCV, wgcv);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, GENERAL_INPUT, general_input);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, MODULE, module, GENERAL_OUTPUT, general_output);
}

static void calcdata_virtual_write_timings(ecu_core_ctx_t *ctx)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_config_common_entity_instance_t i;

  CALCDATA_VIRTUAL_WRITE(ctx, global, i, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, TIMING, timing, KNOCKWINDOW, knockwindow);
  CALCDATA_VIRTUAL_WRITE(ctx, global, i, TIMING, timing, CYBALANCE, cybalance);
}
