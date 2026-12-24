/*
 * calcdata_ignition_pid.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_pid.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_PID_INPUT_RPM = 0,
  CALCDATA_IGNITION_PID_INPUT_IDLE_TARGET_RPM,
  CALCDATA_IGNITION_PID_INPUT_RUNUP_FLAG,
  CALCDATA_IGNITION_PID_INPUT_IDLE_FLAG,
  CALCDATA_IGNITION_PID_INPUT_TRANSITION,
  CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_P,
  CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_I,
  CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_D,

  CALCDATA_IGNITION_PID_INPUT_MAX
}ecu_core_calcdata_ignition_pid_input_t;

typedef enum {
  CALCDATA_IGNITION_PID_OUTPUT_IDLE_PID = 0,

  CALCDATA_IGNITION_PID_OUTPUT_MAX
}ecu_core_calcdata_ignition_pid_output_t;

static void spark_pid(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_PID_INPUT_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_IO,
            .io = {
                .role = CALCDATA_IO_ROLE_CKP,
                .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_IDLE_TARGET_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_TRANSITION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_P] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_I] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_D] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_D
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_PID_OUTPUT_IDLE_PID] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_PID
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_pid,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_PID,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_pid(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_IGNITION_PID_INPUT_RPM].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_IGNITION_PID_INPUT_IDLE_TARGET_RPM].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_IGNITION_PID_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[CALCDATA_IGNITION_PID_INPUT_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *transition = step->inputs[CALCDATA_IGNITION_PID_INPUT_TRANSITION].value;
  const ecu_core_runtime_value_ctx_t *p = step->inputs[CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_P].value;
  const ecu_core_runtime_value_ctx_t *i = step->inputs[CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_I].value;
  const ecu_core_runtime_value_ctx_t *d = step->inputs[CALCDATA_IGNITION_PID_INPUT_IDLE_IGN_ADV_PID_RPM_D].value;
  const ecu_config_calcdata_setup_idle_t *setup = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.state.banks[bank].ignition.pid_rpm;
  math_pid_koffs_t gains = {0};
  time_us_t now = ctx->runtime.global.misc.calc_tick;
  float correction = 0.0f;

  if(setup->use_ign_pid_rpm && ecu_get_value_safe(runup, 0) && rpm->valid && target->valid) {
    if(ecu_get_value_safe(idle, 0) && !transition->valid) {
      gains.Kp = ecu_get_value_safe(p, 0);
      gains.Ki = ecu_get_value_safe(i, 0);
      gains.Kd = ecu_get_value_safe(d, 0);
    }
    math_pid_set_clamp(pid, setup->ign_pid_rpm_min, setup->ign_pid_rpm_max);
    math_pid_set_koffs(pid, &gains);
    math_pid_set_target(pid, target->value);
    correction = math_pid_update(pid, rpm->value, now);
  } else {
    math_pid_reset(pid, now);
  }
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_PID_OUTPUT_IDLE_PID, (ecu_core_runtime_value_ctx_t) {
      .value = correction,
      .valid = true
  });
}

error_t calcdata_ignition_pid_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
