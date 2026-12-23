/*
 * calcdata_idle_control.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_OUTPUTS_INC_CALCDATA_IDLE_CONTROL_H_
#define CORE_CALCDATA_OUTPUTS_INC_CALCDATA_IDLE_CONTROL_H_

#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IDLE_BASE_INPUT_STARTUP = 0,
  CALCDATA_IDLE_BASE_INPUT_DURATION,
  CALCDATA_IDLE_BASE_INPUT_RUNUP,
  CALCDATA_IDLE_BASE_INPUT_ELAPSED,

  CALCDATA_IDLE_BASE_INPUT_MAX
}ecu_core_calcdata_idle_base_input_t;

typedef enum {
  CALCDATA_IDLE_BASE_OUTPUT_POSITION = 0,
  CALCDATA_IDLE_BASE_OUTPUT_MOVING,

  CALCDATA_IDLE_BASE_OUTPUT_MAX
}ecu_core_calcdata_idle_base_output_t;

typedef enum {
  CALCDATA_IDLE_TOTAL_INPUT_RPM = 0,
  CALCDATA_IDLE_TOTAL_INPUT_MAF,

  CALCDATA_IDLE_TOTAL_INPUT_MAX
}ecu_core_calcdata_idle_total_input_t;

typedef enum {
  CALCDATA_IDLE_TOTAL_OUTPUT_FEEDBACK = 0,

  CALCDATA_IDLE_TOTAL_OUTPUT_MAX
}ecu_core_calcdata_idle_total_output_t;

typedef enum {
  CALCDATA_IDLE_PID_INPUT_ACTUAL = 0,
  CALCDATA_IDLE_PID_INPUT_TARGET,
  CALCDATA_IDLE_PID_INPUT_IDLE,
  CALCDATA_IDLE_PID_INPUT_MOVING,
  CALCDATA_IDLE_PID_INPUT_RUNUP,
  CALCDATA_IDLE_PID_INPUT_KP,
  CALCDATA_IDLE_PID_INPUT_KI,
  CALCDATA_IDLE_PID_INPUT_KD,

  CALCDATA_IDLE_PID_INPUT_MAX
}ecu_core_calcdata_idle_pid_input_t;

void calcdata_idle_base(ecu_core_ctx_t *ctx, const void *userdata);
void calcdata_idle_total(ecu_core_ctx_t *ctx, const void *userdata);
float calcdata_idle_feedback(math_pid_ctx_t *pid, const ecu_core_calcdata_instance_t *step,
    float min, float max, bool enabled, time_us_t now);

#endif /* CORE_CALCDATA_OUTPUTS_INC_CALCDATA_IDLE_CONTROL_H_ */
