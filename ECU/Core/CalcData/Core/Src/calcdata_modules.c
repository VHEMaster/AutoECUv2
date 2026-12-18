/*
 * calcdata_modules.c
 *
 *  Created on: May 17, 2025
 *      Author: VHEMaster
 */

#include "calcdata_modules.h"
#include "config_global.h"

#define CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx) ((ctx)->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL])
#define CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, module, instance) ((ctx)->runtime.global.parameters.modules[ECU_MODULE_TYPE_##module][(instance)].params[ECU_COMMON_WRITE])


static void calcdata_module_read_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_read_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_read_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_read_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_read_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);

static void calcdata_module_write_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_coolingfan(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_indication(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_wgcv(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_write_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);

static void calcdata_module_invalidate_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_coolingfan(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_indication(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_wgcv(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);
static void calcdata_module_invalidate_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata);

static const ecu_core_calcdata_modules_ctx_t ecu_core_calcdata_modules_ctx = {
    .modules = {
        [ECU_MODULE_TYPE_ETC] = {
            .max = ECU_MODULE_ETC_MAX,
            .func_read = calcdata_module_read_etc,
            .func_write = calcdata_module_write_etc,
            .func_invalidate = calcdata_module_invalidate_etc,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_VVT] = {
            .max = ECU_MODULE_VVT_MAX,
            .func_read = calcdata_module_read_vvt,
            .func_write = calcdata_module_write_vvt,
            .func_invalidate = calcdata_module_invalidate_vvt,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_GENERAL_INPUT] = {
            .max = ECU_MODULE_GENERAL_INPUT_MAX,
            .func_read = calcdata_module_read_general_input,
            .func_write = calcdata_module_write_general_input,
            .func_invalidate = calcdata_module_invalidate_general_input,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_GENERAL_OUTPUT] = {
            .max = ECU_MODULE_GENERAL_OUTPUT_MAX,
            .func_read = calcdata_module_read_general_output,
            .func_write = calcdata_module_write_general_output,
            .func_invalidate = calcdata_module_invalidate_general_output,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_FUELPUMP] = {
            .max = ECU_MODULE_FUELPUMP_MAX,
            .func_read = NULL,
            .func_write = NULL,
            .func_invalidate = NULL,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_COOLINGFAN] = {
            .max = ECU_MODULE_COOLINGFAN_MAX,
            .func_read = NULL,
            .func_write = calcdata_module_write_coolingfan,
            .func_invalidate = calcdata_module_invalidate_coolingfan,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_IGNPOWER] = {
            .max = ECU_MODULE_IGNPOWER_MAX,
            .func_read = calcdata_module_read_ignpower,
            .func_write = calcdata_module_write_ignpower,
            .func_invalidate = calcdata_module_invalidate_ignpower,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_INDICATION] = {
            .max = ECU_MODULE_INDICATION_MAX,
            .func_read = NULL,
            .func_write = calcdata_module_write_indication,
            .func_invalidate = calcdata_module_invalidate_indication,
            .userdata = NULL,
        },
        [ECU_MODULE_TYPE_WGCV] = {
            .max = ECU_MODULE_WGCV_MAX,
            .func_read = NULL,
            .func_write = calcdata_module_write_wgcv,
            .func_invalidate = calcdata_module_invalidate_wgcv,
            .userdata = NULL,
        },
    },
};

void core_calcdata_modules_read(ecu_core_ctx_t *ctx)
{
  error_t err;
  bool enabled;
  const ecu_core_calcdata_module_ctx_t *module_ctx;
  ecu_module_instance_t instance_max;

  for(uint32_t type = 0; type < ECU_MODULE_TYPE_MAX; type++) {
    module_ctx = &ecu_core_calcdata_modules_ctx.modules[type];
    instance_max = MIN(module_ctx->max, ECU_MODULE_INSTANCE_MAX);

    if(module_ctx->func_read != NULL) {
      for(ecu_module_instance_t instance = 0; instance < instance_max; instance++) {
        err = ecu_modules_get_module_enabled(type, instance, &enabled);
        if(err == E_OK && enabled) {
          module_ctx->func_read(ctx, instance, module_ctx->userdata);
        } else if(module_ctx->func_invalidate != NULL) {
          module_ctx->func_invalidate(ctx, instance, module_ctx->userdata);
        }
      }
    }
  }
}

void core_calcdata_modules_write(ecu_core_ctx_t *ctx)
{
  error_t err;
  bool enabled;
  const ecu_core_calcdata_module_ctx_t *module_ctx;
  ecu_module_instance_t instance_max;

  for(uint32_t type = 0; type < ECU_MODULE_TYPE_MAX; type++) {
    module_ctx = &ecu_core_calcdata_modules_ctx.modules[type];
    instance_max = MIN(module_ctx->max, ECU_MODULE_INSTANCE_MAX);

    if(module_ctx->func_write != NULL) {
      for(ecu_module_instance_t instance = 0; instance < instance_max; instance++) {
        err = ecu_modules_get_module_enabled(type, instance, &enabled);
        if(err == E_OK && enabled) {
          module_ctx->func_write(ctx, instance, module_ctx->userdata);
        }
      }
    }
  }
}

static void calcdata_module_read_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  etc_data_t data;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_ETC][instance].params[ECU_COMMON_READ];

  err = ecu_modules_etc_get_data(instance, &data);
  if(err == E_OK) {
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_ENABLED].value = data.enabled;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_ENABLED].valid = true;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_ACTIVE].value = data.active;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_ACTIVE].valid = true;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_POS_CURRENT].value = data.current_position;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_POS_CURRENT].valid = true;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_POS_TARGET].value = data.target_position;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_POS_TARGET].valid = true;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_AREA_CURRENT].value = data.current_area;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_AREA_CURRENT].valid = true;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_AREA_TARGET].value = data.target_area;
    params_rd_ctx[ECU_MODULE_ETC_READ_PARAM_AREA_TARGET].valid = true;
  } else {
    for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_ETC_READ_PARAM_MAX; i++) {
      params_rd_ctx[i].valid = false;
    }
  }
}

static void calcdata_module_read_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  vvt_data_t data;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_VVT][instance].params[ECU_COMMON_READ];

  err = ecu_modules_vvt_get_data(instance, &data);
  if(err == E_OK) {
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_ENABLED].value = data.enabled;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_ENABLED].valid = true;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_POS_CURRENT].value = data.pos_current;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_POS_CURRENT].valid = true;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_POS_TARGET].value = data.pos_target;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_POS_TARGET].valid = true;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_DUTYCYCLE_CURRENT].value = data.dutycycle_current;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_DUTYCYCLE_CURRENT].valid = true;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_DUTYCYCLE_TARGET].value = data.dutycycle_target;
    params_rd_ctx[ECU_MODULE_VVT_READ_PARAM_DUTYCYCLE_TARGET].valid = true;
  } else {
    for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_VVT_READ_PARAM_MAX; i++) {
      params_rd_ctx[i].valid = false;
    }
  }
}

static void calcdata_module_read_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  ignpower_data_t data;
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_IGNPOWER][instance].params[ECU_COMMON_READ];

  err = ecu_modules_ignpower_get_data(instance, &data);
  if(err == E_OK) {
    params_rd_ctx[ECU_MODULE_IGNPOWER_READ_PARAM_INPUT_ACTIVE].value = (data.input_active) ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE;
    params_rd_ctx[ECU_MODULE_IGNPOWER_READ_PARAM_INPUT_ACTIVE].valid = true;

    params_rd_ctx[ECU_MODULE_IGNPOWER_READ_PARAM_OUTPUT_ACTIVE].value = (data.output_active) ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE;
    params_rd_ctx[ECU_MODULE_IGNPOWER_READ_PARAM_OUTPUT_ACTIVE].valid = true;
  } else {
    for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_IGNPOWER_READ_PARAM_MAX; i++) {
      params_rd_ctx[i].valid = false;
    }
  }
}

static void calcdata_module_read_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_GENERAL_INPUT][instance].params[ECU_COMMON_READ];
  general_input_ctx_t *module;

  do {
    err = ecu_modules_get_general_input_ctx(instance, &module);
    BREAK_IF_ACTION(err != E_OK || module->configured == false, calcdata_module_invalidate_general_input(ctx, instance, userdata));

    for(uint32_t i = 0; i < GENERAL_INPUT_CHANNELS_MAX; i++) {
      params[ECU_MODULE_GENERAL_INPUT_READ_PARAM_VALUE + i] = module->channels[i].data.value;
    }
  } while(0);
}

static void calcdata_module_read_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_GENERAL_OUTPUT][instance].params[ECU_COMMON_READ];
  general_output_ctx_t *module;

  do {
    err = ecu_modules_get_general_output_ctx(instance, &module);
    BREAK_IF_ACTION(err != E_OK || module->configured == false, calcdata_module_invalidate_general_output(ctx, instance, userdata));

    for(uint32_t i = 0; i < GENERAL_OUTPUT_CHANNELS_MAX; i++) {
      const general_output_data_t *data = &module->channels[i].data;
      params[ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_ACTIVE + i].value = data->active.value ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE;
      params[ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_ACTIVE + i].valid = data->active.valid;
      params[ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_FEEDBACK + i] = data->feedback;
    }
  } while(0);
}

static void calcdata_module_write_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, ETC, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_ETC_WRITE_PARAM_ENABLED];
  if(param_wr_ctx->valid) {
      (void)ecu_modules_etc_set_enabled(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET];
  if(param_wr_ctx->valid) {
      (void)ecu_modules_etc_set_target_position(instance, param_wr_ctx->value);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_ETC_WRITE_PARAM_AREA_TARGET];
  if(param_wr_ctx->valid) {
      (void)ecu_modules_etc_set_target_area(instance, param_wr_ctx->value);
  }
}

static void calcdata_module_write_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, VVT, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_VVT_WRITE_PARAM_ENABLED];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_vvt_set_enabled(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_VVT_WRITE_PARAM_POS_TARGET];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_vvt_set_target_position(instance, param_wr_ctx->value);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_VVT_WRITE_PARAM_DUTYCYCLE_TARGET];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_vvt_set_target_dutycycle(instance, param_wr_ctx->value);
  }
}

static void calcdata_module_write_coolingfan(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, COOLINGFAN, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_COOLINGFAN_WRITE_PARAM_ACTIVATE_TRIGGER];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_coolingfan_activate_trigger(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_COOLINGFAN_WRITE_PARAM_EMERGENCY_TRIGGER];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_coolingfan_emergency_trigger(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
}

static void calcdata_module_write_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, IGNPOWER, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_IGNPOWER_WRITE_PARAM_INPUT_OVERRIDE];
  ecu_modules_ignpower_set_input_override(instance, param_wr_ctx->valid,
      param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_IGNPOWER_WRITE_PARAM_OUTPUT_OVERRIDE];
  ecu_modules_ignpower_set_output_override(instance, param_wr_ctx->valid,
      param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);

}

static void calcdata_module_write_indication(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, INDICATION, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_INDICATION_WRITE_PARAM_SET_MANUAL_ENGAGED];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_indication_manual_set(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
}

static void calcdata_module_write_wgcv(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_wr_ctx = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, WGCV, instance);
  ecu_core_runtime_value_ctx_t *param_wr_ctx;

  param_wr_ctx = &params_wr_ctx[ECU_MODULE_WGCV_WRITE_PARAM_ENABLED];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_wgcv_set_enabled(instance, param_wr_ctx->value > ECU_RUNTIME_PARAMETER_FALSE ? true : false);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_WGCV_WRITE_PARAM_TARGET_BOOST];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_wgcv_set_target_boost(instance, param_wr_ctx->value);
  }
  param_wr_ctx = &params_wr_ctx[ECU_MODULE_WGCV_WRITE_PARAM_TARGET_DUTYCYCLE];
  if(param_wr_ctx->valid) {
    (void)ecu_modules_wgcv_set_dutycycle(instance, param_wr_ctx->value);
  }
}

static void calcdata_module_write_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, GENERAL_INPUT, instance);
  general_input_ctx_t *module;

  do {
    err = ecu_modules_get_general_input_ctx(instance, &module);
    BREAK_IF(err != E_OK || module->configured == false);

    for(uint32_t mask = module->active_mask; mask != 0u; mask &= mask - 1u) {
      uint32_t i = POSITION_VAL(mask);
      module->channels[i].source = params[ECU_MODULE_GENERAL_INPUT_WRITE_PARAM_VALUE + i];
    }
  } while(0);
}

static void calcdata_module_write_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  error_t err;
  const ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_MODULE_PARAMETERS_WRITE(ctx, GENERAL_OUTPUT, instance);
  general_output_ctx_t *module;

  do {
    err = ecu_modules_get_general_output_ctx(instance, &module);
    BREAK_IF(err != E_OK || module->configured == false);

    for(uint32_t mask = module->active_mask; mask != 0u; mask &= mask - 1u) {
      uint32_t i = POSITION_VAL(mask);
      module->channels[i].inputs.value = params[ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_VALUE + i];
      module->channels[i].inputs.force = params[ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FORCE + i];
      module->channels[i].inputs.feedback = params[ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FEEDBACK + i];
    }
  } while(0);
}

static void calcdata_module_invalidate_etc(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_ETC][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_ETC_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }
}

static void calcdata_module_invalidate_vvt(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_VVT][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_VVT_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }

}

static void calcdata_module_invalidate_coolingfan(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_COOLINGFAN][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_COOLINGFAN_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }

}

static void calcdata_module_invalidate_ignpower(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_IGNPOWER][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_IGNPOWER_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }
}

static void calcdata_module_invalidate_indication(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_INDICATION][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_INDICATION_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }

}

static void calcdata_module_invalidate_wgcv(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params_rd_ctx = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_WGCV][instance].params[ECU_COMMON_READ];

  for(ecu_runtime_param_index_t i = 0; i < ECU_MODULE_WGCV_READ_PARAM_MAX; i++) {
    params_rd_ctx[i].valid = false;
  }

}

static void calcdata_module_invalidate_general_input(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_GENERAL_INPUT][instance].params[ECU_COMMON_READ];

  memset(params, 0, sizeof(*params) * ECU_MODULE_GENERAL_INPUT_READ_PARAM_MAX);
}

static void calcdata_module_invalidate_general_output(ecu_core_ctx_t *ctx, ecu_module_instance_t instance, void *userdata)
{
  ecu_core_runtime_value_ctx_t *params = CALCDATA_GLOBAL_PARAMETERS_VIRTUAL_INTERNAL(ctx).modules[ECU_MODULE_TYPE_GENERAL_OUTPUT][instance].params[ECU_COMMON_READ];

  memset(params, 0, sizeof(*params) * ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_MAX);
}
