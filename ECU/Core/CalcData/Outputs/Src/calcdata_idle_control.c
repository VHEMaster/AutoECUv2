/*
 * calcdata_idle_control.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_idle_control.h"

void calcdata_idle_base(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_IDLE_BASE_INPUT_STARTUP].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[CALCDATA_IDLE_BASE_INPUT_DURATION].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_IDLE_BASE_INPUT_RUNUP].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[CALCDATA_IDLE_BASE_INPUT_ELAPSED].value;
  bool moving = !ecu_get_value_safe(runup, 0);
  float position = startup->value;

  if(!moving && duration->valid && duration->value > elapsed->value && elapsed->value > 0.0f) {
    position *= 1.0f - elapsed->value / duration->value;
    moving = true;
  }
  calcdata_step_publish(ctx, step, CALCDATA_IDLE_BASE_OUTPUT_POSITION, (ecu_core_runtime_value_ctx_t) {
      .value = position,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_IDLE_BASE_OUTPUT_MOVING, (ecu_core_runtime_value_ctx_t) {
      .value = moving,
      .valid = true
  });
}

void calcdata_idle_total(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_IDLE_TOTAL_INPUT_RPM].value;
  const ecu_core_runtime_value_ctx_t *maf = step->inputs[CALCDATA_IDLE_TOTAL_INPUT_MAF].value;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  float feedback = ecu_get_value_safe(rpm, 0) + ecu_get_value_safe(maf, 0);

  calcdata_step_publish(ctx, step, CALCDATA_IDLE_TOTAL_OUTPUT_FEEDBACK, (ecu_core_runtime_value_ctx_t) {
      .value = CLAMPF(feedback, idle->reg_pid_min, idle->reg_pid_max),
      .valid = true
  });
}

float calcdata_idle_feedback(math_pid_ctx_t *pid, const ecu_core_calcdata_instance_t *step,
    float min, float max, bool enabled, time_us_t now)
{
  const ecu_core_runtime_value_ctx_t *actual = step->inputs[CALCDATA_IDLE_PID_INPUT_ACTUAL].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_IDLE_PID_INPUT_TARGET].value;
  bool idle = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_IDLE].value, 0);
  bool moving = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_MOVING].value, 0);
  bool running = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_RUNUP].value, 0);
  math_pid_koffs_t gains = {0};
  float result;

  if(!enabled || !running || !actual->valid || !target->valid) {
    math_pid_reset(pid, now);
    return 0.0f;
  }
  gains.Kp = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_KP].value, 0.0f);
  if(idle && !moving) {
    gains.Ki = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_KI].value, 0.0f);
    gains.Kd = ecu_get_value_safe(step->inputs[CALCDATA_IDLE_PID_INPUT_KD].value, 0.0f);
  }
  math_pid_set_clamp(pid, min, max);
  math_pid_set_koffs(pid, &gains);
  math_pid_set_target(pid, target->value);
  result = math_pid_update(pid, actual->value, now);
  return !idle && result < 0.0f ? 0.0f : result;
}
