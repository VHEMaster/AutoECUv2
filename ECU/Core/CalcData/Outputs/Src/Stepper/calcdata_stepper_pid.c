/*
 * calcdata_stepper_pid.c
 *
 *  Created on: Dec 24, 2026
 *      Author: VHEMaster
 */

#include "Stepper/calcdata_stepper_pid.h"
#include "Stepper/calcdata_stepper.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "Stepper/calcdata_stepper_channel.h"
#include "calcdata_idle_control.h"

typedef enum {
  CALCDATA_STEPPER_PID_STEP_MAF = 0,
  CALCDATA_STEPPER_PID_STEP_RPM
}ecu_core_calcdata_stepper_pid_step_t;

typedef enum {
  CALCDATA_STEPPER_PID_MAF_OUTPUT_PID_MAF = 0,

  CALCDATA_STEPPER_PID_MAF_OUTPUT_MAX
}ecu_core_calcdata_stepper_pid_maf_output_t;

static void stepper_pid_maf(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t pid_maf_dependencies[] = {
    [CALCDATA_IDLE_PID_INPUT_ACTUAL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_TARGET] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_IDLE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_MOVING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_RUNUP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KI] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KD] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_D
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t pid_maf_outputs[] = {
    [CALCDATA_STEPPER_PID_MAF_OUTPUT_PID_MAF] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_MAF
        }
    },
};

typedef enum {
  CALCDATA_STEPPER_PID_RPM_OUTPUT_PID_RPM = 0,

  CALCDATA_STEPPER_PID_RPM_OUTPUT_MAX
}ecu_core_calcdata_stepper_pid_rpm_output_t;

static void stepper_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t pid_rpm_dependencies[] = {
    [CALCDATA_IDLE_PID_INPUT_ACTUAL] = {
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
    [CALCDATA_IDLE_PID_INPUT_TARGET] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_IDLE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_MOVING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_RUNUP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KI] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_PID_INPUT_KD] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_D
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t pid_rpm_outputs[] = {
    [CALCDATA_STEPPER_PID_RPM_OUTPUT_PID_RPM] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_RPM
        }
    },
};

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_STEPPER_PID_STEP_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .process = stepper_pid_maf,
        .dependencies = pid_maf_dependencies,
        .dependencies_count = ITEMSOF(pid_maf_dependencies),
        .outputs = pid_maf_outputs,
        .outputs_count = ITEMSOF(pid_maf_outputs)
    },
    {
        .id = CALCDATA_STEPPER_PID_STEP_RPM,
        .scope = CALCDATA_SCOPE_BANK,
        .process = stepper_pid_rpm,
        .dependencies = pid_rpm_dependencies,
        .dependencies_count = ITEMSOF(pid_rpm_dependencies),
        .outputs = pid_rpm_outputs,
        .outputs_count = ITEMSOF(pid_rpm_outputs)
    }
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_STEPPER_CHILD_PID,
    .steps = steps,
    .steps_count = ITEMSOF(steps)
};

static void stepper_pid_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.state.banks[bank].stepper.pid_maf;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER && idle->use_reg_pid_maf &&
      stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX;
  float feedback = calcdata_idle_feedback(pid, step, idle->reg_pid_maf_min, idle->reg_pid_maf_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, CALCDATA_STEPPER_PID_MAF_OUTPUT_PID_MAF, (ecu_core_runtime_value_ctx_t) {
      .value = feedback,
      .valid = true
  });
}

static void stepper_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.state.banks[bank].stepper.pid_rpm;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER && idle->use_reg_pid_rpm &&
      stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX;
  float feedback = calcdata_idle_feedback(pid, step, idle->reg_pid_rpm_min, idle->reg_pid_rpm_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, CALCDATA_STEPPER_PID_RPM_OUTPUT_PID_RPM, (ecu_core_runtime_value_ctx_t) {
      .value = feedback,
      .valid = true
  });
}

error_t calcdata_stepper_pid_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
