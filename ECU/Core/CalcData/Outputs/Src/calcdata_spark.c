/*
 * calcdata_spark.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_STEP_STARTUP,
  CALCDATA_IGNITION_STEP_RUNNING,
  CALCDATA_IGNITION_STEP_TRANSITION,
  CALCDATA_IGNITION_STEP_PID,
  CALCDATA_IGNITION_STEP_IDLE,
  CALCDATA_IGNITION_STEP_FINAL,
  CALCDATA_IGNITION_STEP_WRITE,
}ecu_core_calcdata_ignition_step_t;

static void spark_startup(ecu_core_ctx_t *ctx, const void *userdata);
static void spark_running(ecu_core_ctx_t *ctx, const void *userdata);
static void spark_transition(ecu_core_ctx_t *ctx, const void *userdata);
static void spark_pid(ecu_core_ctx_t *ctx, const void *userdata);
static void spark_idle(ecu_core_ctx_t *ctx, const void *userdata);
static void spark_final(ecu_core_ctx_t *ctx, const void *userdata);
static error_t ignition_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void ignition_write(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t ignition_startup_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t ignition_startup_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_STARTUP
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_running_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_APS_IGNITION_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_IGNITION_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_INITIAL_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t ignition_running_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_RUNNING
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_transition_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_DURATION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t ignition_transition_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_pid_dependencies[] = {
    {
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
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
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

static const ecu_core_calcdata_parameter_ref_t ignition_pid_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_PID
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_idle_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_PID
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t ignition_idle_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_final_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_STARTUP
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_RUNNING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t ignition_final_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_FINAL
        }
    },
};

static const ecu_core_calcdata_dependency_t ignition_write_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_FINAL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_step_t ignition_steps[] = {
    {
        .id = CALCDATA_IGNITION_STEP_STARTUP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_startup,
        .dependencies = ignition_startup_dependencies,
        .dependencies_count = ITEMSOF(ignition_startup_dependencies),
        .outputs = ignition_startup_outputs,
        .outputs_count = ITEMSOF(ignition_startup_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_RUNNING,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_running,
        .dependencies = ignition_running_dependencies,
        .dependencies_count = ITEMSOF(ignition_running_dependencies),
        .outputs = ignition_running_outputs,
        .outputs_count = ITEMSOF(ignition_running_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_TRANSITION,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_transition,
        .dependencies = ignition_transition_dependencies,
        .dependencies_count = ITEMSOF(ignition_transition_dependencies),
        .outputs = ignition_transition_outputs,
        .outputs_count = ITEMSOF(ignition_transition_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_PID,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_pid,
        .dependencies = ignition_pid_dependencies,
        .dependencies_count = ITEMSOF(ignition_pid_dependencies),
        .outputs = ignition_pid_outputs,
        .outputs_count = ITEMSOF(ignition_pid_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_IDLE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_idle,
        .dependencies = ignition_idle_dependencies,
        .dependencies_count = ITEMSOF(ignition_idle_dependencies),
        .outputs = ignition_idle_outputs,
        .outputs_count = ITEMSOF(ignition_idle_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_FINAL,
        .scope = CALCDATA_SCOPE_BANK,
        .process = spark_final,
        .dependencies = ignition_final_dependencies,
        .dependencies_count = ITEMSOF(ignition_final_dependencies),
        .outputs = ignition_final_outputs,
        .outputs_count = ITEMSOF(ignition_final_outputs),
    },
    {
        .id = CALCDATA_IGNITION_STEP_WRITE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = ignition_write,
        .configure = ignition_write_configure,
        .dependencies = ignition_write_dependencies,
        .dependencies_count = ITEMSOF(ignition_write_dependencies),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_ignition = {
    .id = CALCDATA_NODE_IGNITION,
    .steps = ignition_steps,
    .steps_count = ITEMSOF(ignition_steps),
};

static void spark_startup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[0].value;
  calcdata_step_publish(ctx, step, 0, *startup);
}

static void spark_running(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *aps = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *tps = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *initial = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[4].value;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  float value = advance->value;
  float low = idle->use_initial_ign_advance ? initial->value : value;

  if(ecu_get_value_safe(position, 0)) {
    value = low;
  } else if(idle->ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_APS && aps->valid) {
    value = BLEND(value, low, aps->value);
  } else if(idle->ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_TPS && tps->valid) {
    value = BLEND(value, low, tps->value);
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = value, .valid = true });
}

static void spark_transition(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *start = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[5].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ecu_get_value_safe(runup, 0) && ecu_get_value_safe(position, 0) && duration->valid &&
      elapsed->value < duration->value && duration->value > 0.0f && start->valid && target->valid) {
    result.value = BLEND(start->value, target->value, elapsed->value / duration->value);
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

static void spark_pid(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *transition = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *p = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *i = step->inputs[6].value;
  const ecu_core_runtime_value_ctx_t *d = step->inputs[7].value;
  const ecu_config_calcdata_setup_idle_t *setup = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.banked.misc.banks[bank].ignition.pid_rpm;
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
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = correction, .valid = true });
}

static void spark_idle(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[1].value;
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = target->value + ecu_get_value_safe(correction, 0), .valid = true });
}

static void spark_final(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *low = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *transition = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *result = startup;

  if(ecu_get_value_safe(runup, 0)) {
    result = transition->valid ? transition : ecu_get_value_safe(idle, 0) ? low : running;
  }
  calcdata_step_publish(ctx, step, 0, *result);
}

static error_t ignition_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_IGNITION,
          .instance = ECU_TIMING_IGNITION_1,
          .read_write = ECU_COMMON_WRITE
      }
  };
  uint32_t count = ECU_TIMING_IGNITION_WRITE_PARAM_B1_END - ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + 1;
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < count; i++) {
      output.direct.bitfield.parameter = ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + builder->instance->location.bank * count + i;
      err = calcdata_builder_output(builder, &output);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void ignition_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[0].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_IGNITION][ECU_TIMING_IGNITION_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ALLOWED].valid = true;
  params[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ALLOWED].value = advance->valid;
  params[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ADVANCE] = *advance;
}

error_t calcdata_ignition_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_ignition;
  } while(0);

  return err;
}
