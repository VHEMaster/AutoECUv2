/*
 * calcdata_virtual.c
 *
 *  Created on: Nov 3, 2025
 *      Author: VHEMaster
 */

#include "config_global.h"
#include "calcdata_virtual.h"


STATIC_INLINE const ecu_core_runtime_value_ctx_t *calcdata_virtual_select_value(
    const ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal)
{
  if(simulated->valid) {
    return simulated;
  } else if(diag->valid) {
    return diag;
  } else if(external->valid) {
    return external;
  } else if(internal->valid) {
    return internal;
  }
  return NULL;
}

static void calcdata_virtual_read_parameters(ecu_core_runtime_value_ctx_t *dest,
    ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal,
    ecu_runtime_param_index_t count, bool mirror)
{
  const ecu_core_runtime_value_ctx_t *value;

  for(ecu_runtime_param_index_t p = 0; p < count; p++) {
    value = calcdata_virtual_select_value(&simulated[p], &diag[p], &external[p], &internal[p]);
    if(value != NULL) {
      dest[p].value = value->value;
      dest[p].valid = true;
      if(mirror && value != &simulated[p]) {
        simulated[p].value = value->value;
      }
    } else {
      dest[p].valid = false;
      if(mirror) {
        simulated[p].valid = false;
      }
    }
  }
}

#define CALCDATA_VIRTUAL_READ(ctx, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global; \
  for(ecu_##typelowercase##_##instlowercase##_t i = 0; i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    calcdata_virtual_read_parameters( \
        global->parameters.typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_READ], \
        ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_READ_PARAM_MAX, true); \
  } \
}

static void calcdata_virtual_write_parameters(ecu_core_runtime_value_ctx_t *dest,
    ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, ecu_core_runtime_value_ctx_t *internal,
    ecu_runtime_param_index_t count)
{
  const ecu_core_runtime_value_ctx_t *value;

  for(ecu_runtime_param_index_t p = 0; p < count; p++) {
    value = calcdata_virtual_select_value(&simulated[p], &diag[p], &external[p], &internal[p]);
    if(value != NULL) {
      dest[p].value = value->value;
      dest[p].valid = true;
      if(value != &simulated[p]) {
        simulated[p].value = value->value;
      }
    } else {
      dest[p].valid = false;
      simulated[p].valid = false;
    }

    internal[p].valid = false;
  }
}

#define CALCDATA_VIRTUAL_WRITE(ctx, TYPEUPPERCASE, typelowercase, INSTUPPERCASE, instlowercase) \
{ \
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global; \
  for(ecu_##typelowercase##_##instlowercase##_t i = 0; i < ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_MAX; i++) { \
    calcdata_virtual_write_parameters( \
        global->parameters.typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].typelowercase##s[ECU_##TYPEUPPERCASE##_TYPE_##INSTUPPERCASE][i].params[ECU_COMMON_WRITE], \
        ECU_##TYPEUPPERCASE##_##INSTUPPERCASE##_WRITE_PARAM_MAX); \
  } \
}

static void calcdata_virtual_read_sensors(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_devices(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_modules(ecu_core_ctx_t *ctx);
static void calcdata_virtual_read_timings(ecu_core_ctx_t *ctx);

static void calcdata_virtual_write_devices(ecu_core_ctx_t *ctx);
static void calcdata_virtual_write_modules(ecu_core_ctx_t *ctx);
static void calcdata_virtual_write_timings(ecu_core_ctx_t *ctx);

static void calcdata_virtual_resolve(ecu_core_runtime_value_ctx_t *dest,
    const ecu_core_runtime_value_ctx_t *simulated, const ecu_core_runtime_value_ctx_t *diag,
    const ecu_core_runtime_value_ctx_t *external, const ecu_core_runtime_value_ctx_t *internal)
{
  if(simulated->valid) {
    *dest = *simulated;
  } else if(diag->valid) {
    *dest = *diag;
  } else if(external->valid) {
    *dest = *external;
  } else {
    *dest = *internal;
  }
}

bool calcdata_virtual_is_overridden(const ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param)
{
  const ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;

  return global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].calcdata[type][instance].params[ECU_COMMON_READ][param].valid ||
      global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].calcdata[type][instance].params[ECU_COMMON_READ][param].valid ||
      global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].calcdata[type][instance].params[ECU_COMMON_READ][param].valid;
}

const ecu_core_runtime_value_ctx_t *calcdata_virtual_publish(ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param,
    const ecu_core_runtime_value_ctx_t *value)
{
  ecu_core_runtime_global_ctx_t *global = &ctx->runtime.global;
  ecu_core_runtime_value_ctx_t *internal = &global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[type][instance].params[ECU_COMMON_READ][param];
  ecu_core_runtime_value_ctx_t *final = &global->parameters.calcdata[type][instance].params[ECU_COMMON_READ][param];

  if(value != NULL) {
    *internal = *value;
  } else {
    internal->valid = false;
  }

  calcdata_virtual_resolve(final,
      &global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED].calcdata[type][instance].params[ECU_COMMON_READ][param],
      &global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG].calcdata[type][instance].params[ECU_COMMON_READ][param],
      &global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL].calcdata[type][instance].params[ECU_COMMON_READ][param],
      internal);

  return final;
}

void calcdata_virtual_read(ecu_core_ctx_t *ctx)
{
  calcdata_virtual_read_sensors(ctx);
  calcdata_virtual_read_devices(ctx);
  calcdata_virtual_read_modules(ctx);
  calcdata_virtual_read_timings(ctx);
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
  bool valid = false;

  ecu_config_common_entity_type_t type_max;
  ecu_config_common_entity_instance_t instance_max;
  const ecu_core_runtime_global_instance_parameters_ctx_t *param_ctx_src;
  const ecu_core_runtime_value_ctx_t *param_value_src;

  ecu_core_runtime_global_instance_parameters_ctx_t *param_ctx_dst;
  ecu_core_runtime_value_ctx_t *param_value_dst;

  do {
    err = ecu_config_common_get_entity_type_max(ECU_COMMON_ENTITY_SENSOR, &type_max);
    BREAK_IF(err != E_OK);

    for(ecu_config_common_entity_type_t t = 0; t < type_max; t++) {
      err = ecu_config_common_get_entity_type_instance_max(ECU_COMMON_ENTITY_SENSOR, t, &instance_max);
      BREAK_IF(err != E_OK);
      for(ecu_config_common_entity_instance_t i = 0; i < instance_max; i++) {
        param_ctx_dst = &ctx->runtime.global.parameters.sensors[t][i];
        for(ecu_runtime_param_index_t p = 0; p < param_ctx_dst->count[ECU_COMMON_READ]; p++) {
          valid = false;
          param_value_dst = &param_ctx_dst->params[ECU_COMMON_READ][p];
          for(ecu_core_runtime_parameters_virtual_source_t s = 0; s < ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX; s++) {
            param_ctx_src = &ctx->runtime.global.parameters_virtual[s].sensors[t][i];
            param_value_src = &param_ctx_src->params[ECU_COMMON_READ][p];
            if(param_value_src->valid) {
              param_value_dst->value = param_value_src->value;
              param_value_dst->valid = param_value_src->valid;
              valid = true;
              break;
            }
          }
          if(valid != true) {
            param_value_dst->valid = false;
          }
        }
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
}

static void calcdata_virtual_read_timings(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_READ(ctx, TIMING, timing, INJECTION, injection);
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
}

static void calcdata_virtual_write_timings(ecu_core_ctx_t *ctx)
{
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, IGNITION, ignition);
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, INJECTION, injection);
  CALCDATA_VIRTUAL_WRITE(ctx, TIMING, timing, KNOCKWINDOW, knockwindow);
}
