/*
 * calcdata_engine_state.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_scheduler.h"
#include "config_global.h"

#include "calcdata_flags.h"
#include "powermoding.h"

static const ecu_core_runtime_value_ctx_t *engine_previous(const ecu_core_ctx_t *ctx)
{
  return ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];
}

static void engine_rotation(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *state = engine_previous(ctx);
  const ecu_config_calcdata_setup_t *setup = &ctx->calibration->calcdata.setup;
  bool runup = state[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool rundown = state[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  ecu_powermoding_mode_t mode;

  if(!rpm->valid || rpm->value < setup->runup_rpm_threshold_low) {
    runup = false;
  } else if(rpm->value > setup->runup_rpm_threshold_high) {
    runup = true;
  }
  if(powermoding_mode_get(&mode) == E_OK) {
    if(mode > POWERMODING_MODE_IGN_RUNDOWN) {
      rundown = false;
    } else if(rpm->valid || runup) {
      rundown = true;
    }
  }
  (void)calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = rpm->valid, .valid = true });
  (void)calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = runup, .valid = true });
  (void)calcdata_step_publish(ctx, step, 2, (ecu_core_runtime_value_ctx_t){ .value = rundown, .valid = true });
}

static void engine_time(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *state = engine_previous(ctx);
  float total = state[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL].value;
  float current = state[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT].value;
  time_us_t now = ctx->runtime.global.misc.calc_tick;
  float delta = time_diff(now, ctx->runtime.global.misc.calc_tick_last) * TIME_S_IN_US;

  ctx->runtime.global.misc.calc_tick_last = now;
  if(ecu_get_value_safe(runup, 0)) {
    current += delta;
    total += delta;
  } else {
    current = 0.0f;
  }
  (void)calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = current, .valid = true });
  (void)calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = total, .valid = true });
}

static error_t deviation_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  builder->disabled = ctx->calibration->calcdata.processing_flags.disable_idle;
  builder->virtual_outputs = true;
  return E_OK;
}

static void engine_deviation(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[1].value;
  float value = 1.0f;

  if(rpm->valid && target->valid && target->value != 0.0f) {
    value = rpm->value / target->value;
  }
  (void)calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = value, .valid = true });
}

static error_t idle_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t dependencies[] = {
      { .parameter = { .address = CALCDATA_ADDRESS_BANK, .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_L } },
      { .parameter = { .address = CALCDATA_ADDRESS_BANK, .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_H } },
      { .parameter = { .address = CALCDATA_ADDRESS_BANK } }
  };
  ecu_core_calcdata_parameter_ref_t *position = &dependencies[2].parameter;
  error_t err;

  switch(ctx->calibration->calcdata.setup.idle.pos_flag_mode) {
    case CALCDATA_IDLE_POS_FLAG_MODE_APS:
      position->address = CALCDATA_ADDRESS_GLOBAL;
      position->global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION;
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_MAP:
      position->bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE;
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_TPS:
      position->bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION;
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_MAF:
      position->bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_MAF_MASSAIRFLOW;
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_NONE:
      break;
    default:
      return E_PARAM;
  }

  for(ecu_bank_t bank = 0; bank < ctx->calibration->cylinders.banks_count; bank++) {
    for(uint32_t i = 0; i < ITEMSOF(dependencies); i++) {
      if(i == 2 && ctx->calibration->calcdata.setup.idle.pos_flag_mode == CALCDATA_IDLE_POS_FLAG_MODE_NONE) {
        continue;
      }
      if(dependencies[i].parameter.address == CALCDATA_ADDRESS_BANK) {
        dependencies[i].parameter.bank.instance = bank;
      }
      err = calcdata_builder_input(builder, &dependencies[i]);
      RETURN_IF(err != E_OK, err);
    }
  }
  return E_OK;
}

static void engine_idle(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *state = engine_previous(ctx);
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[step->inputs_count - 1].value;
  bool running = ecu_get_value_safe(step->inputs[step->inputs_count - 2].value, 0);
  bool high = running && state[ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG].value;
  float limit = state[ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG].value ? idle->pos_flag_thr_h : idle->pos_flag_thr_l;
  bool position = idle->pos_flag_mode != CALCDATA_IDLE_POS_FLAG_MODE_NONE;
  bool speed = rpm->valid;
  uint32_t stride = position ? 3 : 2;

  for(uint32_t i = 0; i < ctx->runtime.global.banks_count; i++) {
    const ecu_core_calcdata_binding_t *inputs = &step->inputs[i * stride];
    const ecu_core_runtime_value_ctx_t *threshold = inputs[high].value;

    speed &= threshold->valid && rpm->value <= threshold->value;
    if(position) {
      position = inputs[2].value->valid && inputs[2].value->value <= limit;
    }
  }
  (void)calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = position, .valid = true });
  (void)calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = speed, .valid = true });
}

static void engine_idle_flags(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *speed = step->inputs[2].value;
  bool idle = ecu_get_value_safe(runup, 0) && ecu_get_value_safe(position, 0);
  bool low = ecu_get_value_safe(speed, 0);

  (void)calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = idle && low, .valid = true });
  (void)calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = idle && !low, .valid = true });
}

static void engine_flags(ecu_core_ctx_t *ctx, const void *userdata)
{
  calcdata_flags_update(ctx);
}

typedef enum {
  CALCDATA_ENGINE_ROTATION_STATE_STEP_ROTATION,
}ecu_core_calcdata_engine_rotation_state_step_t;

static const ecu_core_calcdata_dependency_t engine_rotation_state_rotation_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_DIRECT, .direct.bitfield = { .entity = ECU_COMMON_ENTITY_TIMING, .type = ECU_TIMING_TYPE_BASE, .instance = ECU_TIMING_BASE_1, .read_write = ECU_COMMON_READ, .parameter = ECU_TIMING_BASE_READ_PARAM_RPM } },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_parameter_ref_t engine_rotation_state_rotation_outputs[] = {
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG },
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG },
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG },
};

static const ecu_core_calcdata_step_t engine_rotation_state_steps[] = {
    {
        .id = CALCDATA_ENGINE_ROTATION_STATE_STEP_ROTATION,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_rotation,
        .dependencies = engine_rotation_state_rotation_dependencies,
        .dependencies_count = ITEMSOF(engine_rotation_state_rotation_dependencies),
        .outputs = engine_rotation_state_rotation_outputs,
        .outputs_count = ITEMSOF(engine_rotation_state_rotation_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_engine_rotation_state = {
    .id = CALCDATA_NODE_ENGINE_ROTATION_STATE,
    .steps = engine_rotation_state_steps,
    .steps_count = ITEMSOF(engine_rotation_state_steps),
};

typedef enum {
  CALCDATA_ENGINE_IDLE_STATE_STEP_DEVIATION,
  CALCDATA_ENGINE_IDLE_STATE_STEP_THRESHOLDS,
  CALCDATA_ENGINE_IDLE_STATE_STEP_FLAGS,
}ecu_core_calcdata_engine_idle_state_step_t;

static const ecu_core_calcdata_dependency_t engine_idle_state_deviation_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_IO, .io = { .role = CALCDATA_IO_ROLE_CKP, .slot = ECU_CONFIG_IO_CKP_PRIMARY, .read_write = ECU_COMMON_READ, .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM } },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_BANK, .bank = { .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK, .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM } },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_parameter_ref_t engine_idle_state_deviation_outputs[] = {
    { .address = CALCDATA_ADDRESS_BANK, .bank = { .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK, .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION } },
};

static const ecu_core_calcdata_dependency_t engine_idle_state_thresholds_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_IO, .io = { .role = CALCDATA_IO_ROLE_CKP, .slot = ECU_CONFIG_IO_CKP_PRIMARY, .read_write = ECU_COMMON_READ, .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM } },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_parameter_ref_t engine_idle_state_thresholds_outputs[] = {
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG },
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG },
};

static const ecu_core_calcdata_dependency_t engine_idle_state_flags_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_parameter_ref_t engine_idle_state_flags_outputs[] = {
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG },
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG },
};

static const ecu_core_calcdata_step_t engine_idle_state_steps[] = {
    {
        .id = CALCDATA_ENGINE_IDLE_STATE_STEP_DEVIATION,
        .scope = CALCDATA_SCOPE_BANK,
        .process = engine_deviation,
        .configure = deviation_configure,
        .dependencies = engine_idle_state_deviation_dependencies,
        .dependencies_count = ITEMSOF(engine_idle_state_deviation_dependencies),
        .outputs = engine_idle_state_deviation_outputs,
        .outputs_count = ITEMSOF(engine_idle_state_deviation_outputs),
    },
    {
        .id = CALCDATA_ENGINE_IDLE_STATE_STEP_THRESHOLDS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_idle,
        .configure = idle_configure,
        .dependencies = engine_idle_state_thresholds_dependencies,
        .dependencies_count = ITEMSOF(engine_idle_state_thresholds_dependencies),
        .outputs = engine_idle_state_thresholds_outputs,
        .outputs_count = ITEMSOF(engine_idle_state_thresholds_outputs),
    },
    {
        .id = CALCDATA_ENGINE_IDLE_STATE_STEP_FLAGS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_idle_flags,
        .dependencies = engine_idle_state_flags_dependencies,
        .dependencies_count = ITEMSOF(engine_idle_state_flags_dependencies),
        .outputs = engine_idle_state_flags_outputs,
        .outputs_count = ITEMSOF(engine_idle_state_flags_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_engine_idle_state = {
    .id = CALCDATA_NODE_ENGINE_IDLE_STATE,
    .steps = engine_idle_state_steps,
    .steps_count = ITEMSOF(engine_idle_state_steps),
};

typedef enum {
  CALCDATA_ENGINE_RUNNING_TIME_STEP_TIME,
}ecu_core_calcdata_engine_running_time_step_t;

static const ecu_core_calcdata_dependency_t engine_running_time_time_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_parameter_ref_t engine_running_time_time_outputs[] = {
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT },
    { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL },
};

static const ecu_core_calcdata_step_t engine_running_time_steps[] = {
    {
        .id = CALCDATA_ENGINE_RUNNING_TIME_STEP_TIME,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_time,
        .dependencies = engine_running_time_time_dependencies,
        .dependencies_count = ITEMSOF(engine_running_time_time_dependencies),
        .outputs = engine_running_time_time_outputs,
        .outputs_count = ITEMSOF(engine_running_time_time_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_engine_running_time = {
    .id = CALCDATA_NODE_ENGINE_RUNNING_TIME,
    .steps = engine_running_time_steps,
    .steps_count = ITEMSOF(engine_running_time_steps),
};

typedef enum {
  CALCDATA_ENGINE_STATE_STEP_POWERMODING,
}ecu_core_calcdata_engine_state_step_t;

static const ecu_core_calcdata_dependency_t engine_state_powermoding_dependencies[] = {
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT },
      .time = CALCDATA_DEPENDENCY_CURRENT },
    { .parameter = { .address = CALCDATA_ADDRESS_GLOBAL, .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL },
      .time = CALCDATA_DEPENDENCY_CURRENT },
};

static const ecu_core_calcdata_step_t engine_state_steps[] = {
    {
        .id = CALCDATA_ENGINE_STATE_STEP_POWERMODING,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_flags,
        .dependencies = engine_state_powermoding_dependencies,
        .dependencies_count = ITEMSOF(engine_state_powermoding_dependencies),
    },
};

static const ecu_core_calcdata_node_t * const engine_state_children[] = {
    &calcdata_node_engine_rotation_state,
    &calcdata_node_engine_idle_state,
    &calcdata_node_engine_running_time,
};

const ecu_core_calcdata_node_t calcdata_node_engine_state = {
    .id = CALCDATA_NODE_ENGINE_STATE,
    .steps = engine_state_steps,
    .steps_count = ITEMSOF(engine_state_steps),
    .children = engine_state_children,
    .children_count = ITEMSOF(engine_state_children),
};
