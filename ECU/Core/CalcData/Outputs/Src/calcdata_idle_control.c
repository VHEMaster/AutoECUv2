/*
 * calcdata_idle_control.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_etc.h"
#include "calcdata_stepper.h"
#include "calcdata_tps.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_ETC_STEP_BASE,
  CALCDATA_ETC_STEP_PID_RPM,
  CALCDATA_ETC_STEP_PID_MAF,
  CALCDATA_ETC_STEP_TOTAL,
  CALCDATA_ETC_STEP_POSITION,
  CALCDATA_ETC_STEP_WRITE,
  CALCDATA_ETC_STEP_INFLUENCE,
}ecu_core_calcdata_etc_step_t;

typedef enum {
  CALCDATA_STEPPER_STEP_BASE,
  CALCDATA_STEPPER_STEP_PID_RPM,
  CALCDATA_STEPPER_STEP_PID_MAF,
  CALCDATA_STEPPER_STEP_TOTAL,
  CALCDATA_STEPPER_STEP_POSITION,
  CALCDATA_STEPPER_STEP_WRITE,
}ecu_core_calcdata_stepper_step_t;

typedef enum {
  CALCDATA_TPS_STEP_INFLUENCE,
}ecu_core_calcdata_tps_step_t;

static void idle_total(ecu_core_ctx_t *ctx, const void *userdata);
static void idle_base(ecu_core_ctx_t *ctx, const void *userdata);
static void etc_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata);
static void etc_pid_maf(ecu_core_ctx_t *ctx, const void *userdata);
static void etc_position(ecu_core_ctx_t *ctx, const void *userdata);
static error_t etc_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void etc_write(ecu_core_ctx_t *ctx, const void *userdata);
static void etc_influence(ecu_core_ctx_t *ctx, const void *userdata);
static void stepper_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata);
static void stepper_pid_maf(ecu_core_ctx_t *ctx, const void *userdata);
static void stepper_position(ecu_core_ctx_t *ctx, const void *userdata);
static error_t stepper_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void stepper_write(ecu_core_ctx_t *ctx, const void *userdata);
static void tps_influence(ecu_core_ctx_t *ctx, const void *userdata);

static const uint32_t etc_parameters[] = {
    ECU_MODULE_ETC_WRITE_PARAM_ENABLED,
    ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET,
    ECU_MODULE_ETC_WRITE_PARAM_AREA_TARGET,
};

static const ecu_core_calcdata_dependency_t etc_base_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNUP_MOVE_TIME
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_base_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_BASE
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_MOVING
        }
    },
};

static const ecu_core_calcdata_dependency_t etc_pid_rpm_dependencies[] = {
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_MOVING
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
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_D
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_pid_rpm_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_RPM
        }
    },
};

static const ecu_core_calcdata_dependency_t etc_pid_maf_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW
            }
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
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_MOVING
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
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_D
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_pid_maf_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_MAF
        }
    },
};

static const ecu_core_calcdata_dependency_t etc_total_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_MAF
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_total_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_TOTAL
        }
    },
};

static const ecu_core_calcdata_dependency_t etc_position_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_BASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_TOTAL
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNDOWN_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_IDLE_TARGET_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STOPPED_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNNING_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_position_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_POSITION
        }
    },
};

static const ecu_core_calcdata_dependency_t etc_influence_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_APS_IGNITION_CTRL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t etc_influence_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_APS_IGNITION_INFLUENCE
        }
    },
};

static const ecu_core_calcdata_step_t etc_steps[] = {
    {
        .id = CALCDATA_ETC_STEP_BASE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = idle_base,
        .dependencies = etc_base_dependencies,
        .dependencies_count = ITEMSOF(etc_base_dependencies),
        .outputs = etc_base_outputs,
        .outputs_count = ITEMSOF(etc_base_outputs),
    },
    {
        .id = CALCDATA_ETC_STEP_PID_RPM,
        .scope = CALCDATA_SCOPE_BANK,
        .process = etc_pid_rpm,
        .dependencies = etc_pid_rpm_dependencies,
        .dependencies_count = ITEMSOF(etc_pid_rpm_dependencies),
        .outputs = etc_pid_rpm_outputs,
        .outputs_count = ITEMSOF(etc_pid_rpm_outputs),
    },
    {
        .id = CALCDATA_ETC_STEP_PID_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .process = etc_pid_maf,
        .dependencies = etc_pid_maf_dependencies,
        .dependencies_count = ITEMSOF(etc_pid_maf_dependencies),
        .outputs = etc_pid_maf_outputs,
        .outputs_count = ITEMSOF(etc_pid_maf_outputs),
    },
    {
        .id = CALCDATA_ETC_STEP_TOTAL,
        .scope = CALCDATA_SCOPE_BANK,
        .process = idle_total,
        .dependencies = etc_total_dependencies,
        .dependencies_count = ITEMSOF(etc_total_dependencies),
        .outputs = etc_total_outputs,
        .outputs_count = ITEMSOF(etc_total_outputs),
    },
    {
        .id = CALCDATA_ETC_STEP_POSITION,
        .scope = CALCDATA_SCOPE_BANK,
        .process = etc_position,
        .dependencies = etc_position_dependencies,
        .dependencies_count = ITEMSOF(etc_position_dependencies),
        .outputs = etc_position_outputs,
        .outputs_count = ITEMSOF(etc_position_outputs),
    },
    {
        .id = CALCDATA_ETC_STEP_WRITE,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = etc_write,
        .configure = etc_write_configure,
    },
    {
        .id = CALCDATA_ETC_STEP_INFLUENCE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = etc_influence,
        .dependencies = etc_influence_dependencies,
        .dependencies_count = ITEMSOF(etc_influence_dependencies),
        .outputs = etc_influence_outputs,
        .outputs_count = ITEMSOF(etc_influence_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_etc = {
    .id = CALCDATA_NODE_ETC,
    .steps = etc_steps,
    .steps_count = ITEMSOF(etc_steps),
};

static const uint32_t stepper_parameters[] = {
    ECU_DEVICE_STEPPER_WRITE_PARAM_ENABLED,
    ECU_DEVICE_STEPPER_WRITE_PARAM_POS_TARGET,
};

static const ecu_core_calcdata_dependency_t stepper_base_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_STARTUP_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t stepper_base_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_BASE
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
        }
    },
};

static const ecu_core_calcdata_dependency_t stepper_pid_rpm_dependencies[] = {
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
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
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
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

static const ecu_core_calcdata_parameter_ref_t stepper_pid_rpm_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_RPM
        }
    },
};

static const ecu_core_calcdata_dependency_t stepper_pid_maf_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW
            }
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
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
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
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_P
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_I
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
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

static const ecu_core_calcdata_parameter_ref_t stepper_pid_maf_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_MAF
        }
    },
};

static const ecu_core_calcdata_dependency_t stepper_total_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_MAF
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t stepper_total_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_TOTAL
        }
    },
};

static const ecu_core_calcdata_dependency_t stepper_position_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_BASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_TOTAL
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
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNDOWN_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_IDLE_TARGET_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t stepper_position_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_POSITION
        }
    },
};

static const ecu_core_calcdata_step_t stepper_steps[] = {
    {
        .id = CALCDATA_STEPPER_STEP_BASE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = idle_base,
        .dependencies = stepper_base_dependencies,
        .dependencies_count = ITEMSOF(stepper_base_dependencies),
        .outputs = stepper_base_outputs,
        .outputs_count = ITEMSOF(stepper_base_outputs),
    },
    {
        .id = CALCDATA_STEPPER_STEP_PID_RPM,
        .scope = CALCDATA_SCOPE_BANK,
        .process = stepper_pid_rpm,
        .dependencies = stepper_pid_rpm_dependencies,
        .dependencies_count = ITEMSOF(stepper_pid_rpm_dependencies),
        .outputs = stepper_pid_rpm_outputs,
        .outputs_count = ITEMSOF(stepper_pid_rpm_outputs),
    },
    {
        .id = CALCDATA_STEPPER_STEP_PID_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .process = stepper_pid_maf,
        .dependencies = stepper_pid_maf_dependencies,
        .dependencies_count = ITEMSOF(stepper_pid_maf_dependencies),
        .outputs = stepper_pid_maf_outputs,
        .outputs_count = ITEMSOF(stepper_pid_maf_outputs),
    },
    {
        .id = CALCDATA_STEPPER_STEP_TOTAL,
        .scope = CALCDATA_SCOPE_BANK,
        .process = idle_total,
        .dependencies = stepper_total_dependencies,
        .dependencies_count = ITEMSOF(stepper_total_dependencies),
        .outputs = stepper_total_outputs,
        .outputs_count = ITEMSOF(stepper_total_outputs),
    },
    {
        .id = CALCDATA_STEPPER_STEP_POSITION,
        .scope = CALCDATA_SCOPE_BANK,
        .process = stepper_position,
        .dependencies = stepper_position_dependencies,
        .dependencies_count = ITEMSOF(stepper_position_dependencies),
        .outputs = stepper_position_outputs,
        .outputs_count = ITEMSOF(stepper_position_outputs),
    },
    {
        .id = CALCDATA_STEPPER_STEP_WRITE,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = stepper_write,
        .configure = stepper_write_configure,
    },
};

static const ecu_core_calcdata_node_t calcdata_node_stepper = {
    .id = CALCDATA_NODE_STEPPER,
    .steps = stepper_steps,
    .steps_count = ITEMSOF(stepper_steps),
};

static const ecu_core_calcdata_dependency_t tps_influence_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TPS_IGNITION_CTRL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t tps_influence_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_IGNITION_INFLUENCE
        }
    },
};

static const ecu_core_calcdata_step_t tps_steps[] = {
    {
        .id = CALCDATA_TPS_STEP_INFLUENCE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = tps_influence,
        .dependencies = tps_influence_dependencies,
        .dependencies_count = ITEMSOF(tps_influence_dependencies),
        .outputs = tps_influence_outputs,
        .outputs_count = ITEMSOF(tps_influence_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_tps = {
    .id = CALCDATA_NODE_TPS,
    .steps = tps_steps,
    .steps_count = ITEMSOF(tps_steps),
};

static float idle_feedback(math_pid_ctx_t *pid, const ecu_core_calcdata_instance_t *step,
    float min, float max, bool enabled, time_us_t now)
{
  const ecu_core_runtime_value_ctx_t *actual = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[1].value;
  bool idle = ecu_get_value_safe(step->inputs[2].value, 0);
  bool moving = ecu_get_value_safe(step->inputs[3].value, 0);
  bool running = ecu_get_value_safe(step->inputs[4].value, 0);
  math_pid_koffs_t gains = {0};
  float result;

  if(!enabled || !running || !actual->valid || !target->valid) {
    math_pid_reset(pid, now);
    return 0.0f;
  }
  gains.Kp = ecu_get_value_safe(step->inputs[5].value, 0.0f);
  if(idle && !moving) {
    gains.Ki = ecu_get_value_safe(step->inputs[6].value, 0.0f);
    gains.Kd = ecu_get_value_safe(step->inputs[7].value, 0.0f);
  }
  math_pid_set_clamp(pid, min, max);
  math_pid_set_koffs(pid, &gains);
  math_pid_set_target(pid, target->value);
  result = math_pid_update(pid, actual->value, now);
  return !idle && result < 0.0f ? 0.0f : result;
}

static void idle_total(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *maf = step->inputs[1].value;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  float feedback = ecu_get_value_safe(rpm, 0) + ecu_get_value_safe(maf, 0);

  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = CLAMPF(feedback, idle->reg_pid_min, idle->reg_pid_max), .valid = true });
}

static void idle_base(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[3].value;
  bool moving = !ecu_get_value_safe(runup, 0);
  float position = startup->value;

  if(!moving && duration->valid && duration->value > elapsed->value && elapsed->value > 0.0f) {
    position *= 1.0f - elapsed->value / duration->value;
    moving = true;
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = position, .valid = true });
  calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = moving, .valid = true });
}

static uint32_t etc_channel(const ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  uint32_t channel = ctx->calibration->io.banked.global.common.module_etc[ECU_CONFIG_IO_ETC_PRIMARY];

  if(channel >= ECU_MODULE_ETC_MAX) {
    channel = ctx->calibration->io.banked.banks[bank].common.module_etc[ECU_CONFIG_IO_ETC_PRIMARY];
  }
  return channel;
}

static void etc_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.banked.misc.banks[bank].etc.pid_rpm;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_ETC && idle->use_reg_pid_rpm &&
      etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX;
  float feedback = idle_feedback(pid, step, idle->reg_pid_rpm_min, idle->reg_pid_rpm_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = feedback, .valid = true });
}

static void etc_pid_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.banked.misc.banks[bank].etc.pid_maf;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_ETC && idle->use_reg_pid_maf &&
      etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX;
  float feedback = idle_feedback(pid, step, idle->reg_pid_maf_min, idle->reg_pid_maf_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = feedback, .valid = true });
}

static void etc_position(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *moving = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *feedback = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *rundown = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *park = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[6].value;
  const ecu_core_runtime_value_ctx_t *stopped = step->inputs[7].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[8].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[9].value;
  float position = base->value;

  if(ecu_get_value_safe(rundown, 0)) {
    position = park->value;
  } else if(ecu_get_value_safe(runup, 0)) {
    position = target->value + ecu_get_value_safe(feedback, 0);
    position += running->value * ((100.0f - target->value) * 0.01f);
    if(ecu_get_value_safe(moving, 0)) {
      position = MAX(position, base->value);
    }
  } else {
    position += stopped->value * ((100.0f - startup->value) * 0.01f);
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = position, .valid = etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX });
}

static error_t etc_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_POSITION
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_MODULE,
          .type = ECU_MODULE_TYPE_ETC,
          .read_write = ECU_COMMON_WRITE
      }
  };
  error_t err = E_OK;

  do {
    for(ecu_bank_t bank = 0; bank < ctx->calibration->cylinders.banks_count; bank++) {
      input.parameter.bank.instance = bank;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < ECU_MODULE_ETC_MAX; i++) {
      output.direct.bitfield.instance = i;
      for(uint32_t j = 0; j < ITEMSOF(etc_parameters); j++) {
        output.direct.bitfield.parameter = etc_parameters[j];
        err = calcdata_builder_output(builder, &output);
        BREAK_IF(err != E_OK);
      }
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void etc_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_global_parameters_ctx_t *internal = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL];
  ecu_core_runtime_value_ctx_t *params;
  uint32_t count;
  float sum;

  for(uint32_t i = 0; i < ECU_MODULE_ETC_MAX; i++) {
    params = internal->modules[ECU_MODULE_TYPE_ETC][i].params[ECU_COMMON_WRITE];
    count = 0;
    sum = 0.0f;

    for(ecu_bank_t bank = 0; bank < step->inputs_count; bank++) {
      if(etc_channel(ctx, bank) == i && step->inputs[bank].value->valid) {
        sum += step->inputs[bank].value->value;
        count++;
      }
    }
    params[ECU_MODULE_ETC_WRITE_PARAM_ENABLED].value = count > 0;
    params[ECU_MODULE_ETC_WRITE_PARAM_ENABLED].valid = true;
    params[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET].valid = count > 0;
    params[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET].value = count ? sum / count : 0.0f;
    params[ECU_MODULE_ETC_WRITE_PARAM_AREA_TARGET].valid = false;
  }
}

static void etc_influence(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *threshold = step->inputs[1].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ctx->calibration->calcdata.setup.idle.ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_APS &&
      position->valid && threshold->valid && etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX) {
    if(threshold->value > 0.0f && position->value < threshold->value) {
      result.value = 1.0f - position->value / threshold->value;
    }
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

static uint32_t stepper_channel(const ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  uint32_t channel = ctx->calibration->io.banked.global.common.device_stepper[ECU_CONFIG_IO_STEPPER_IDLEVALVE];

  if(channel >= ECU_DEVICE_STEPPER_MAX) {
    channel = ctx->calibration->io.banked.banks[bank].common.device_stepper[ECU_CONFIG_IO_STEPPER_IDLEVALVE];
  }
  return channel;
}

static void stepper_pid_rpm(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.banked.misc.banks[bank].stepper.pid_rpm;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER && idle->use_reg_pid_rpm &&
      stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX;
  float feedback = idle_feedback(pid, step, idle->reg_pid_rpm_min, idle->reg_pid_rpm_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = feedback, .valid = true });
}

static void stepper_pid_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  math_pid_ctx_t *pid = &ctx->runtime.banked.misc.banks[bank].stepper.pid_maf;
  bool enabled = idle->regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER && idle->use_reg_pid_maf &&
      stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX;
  float feedback = idle_feedback(pid, step, idle->reg_pid_maf_min, idle->reg_pid_maf_max, enabled,
      ctx->runtime.global.misc.calc_tick);

  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = feedback, .valid = true });
}

static void stepper_position(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *moving = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *feedback = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *rundown = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *park = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[6].value;
  float position = base->value;

  if(ecu_get_value_safe(rundown, 0)) {
    position = park->value;
  } else if(ecu_get_value_safe(runup, 0)) {
    position = target->value + ecu_get_value_safe(feedback, 0);
    if(ecu_get_value_safe(moving, 0)) {
      position = MAX(position, base->value);
    }
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = position, .valid = stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX });
}

static error_t stepper_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_POSITION
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_DEVICE,
          .type = ECU_DEVICE_TYPE_STEPPER,
          .read_write = ECU_COMMON_WRITE
      }
  };
  error_t err = E_OK;

  do {
    for(ecu_bank_t bank = 0; bank < ctx->calibration->cylinders.banks_count; bank++) {
      input.parameter.bank.instance = bank;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < ECU_DEVICE_STEPPER_MAX; i++) {
      output.direct.bitfield.instance = i;
      for(uint32_t j = 0; j < ITEMSOF(stepper_parameters); j++) {
        output.direct.bitfield.parameter = stepper_parameters[j];
        err = calcdata_builder_output(builder, &output);
        BREAK_IF(err != E_OK);
      }
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void stepper_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_global_parameters_ctx_t *internal = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL];
  ecu_core_runtime_value_ctx_t *params;
  uint32_t count;
  float sum;

  for(uint32_t i = 0; i < ECU_DEVICE_STEPPER_MAX; i++) {
    params = internal->devices[ECU_DEVICE_TYPE_STEPPER][i].params[ECU_COMMON_WRITE];
    count = 0;
    sum = 0.0f;

    for(ecu_bank_t bank = 0; bank < step->inputs_count; bank++) {
      if(stepper_channel(ctx, bank) == i && step->inputs[bank].value->valid) {
        sum += step->inputs[bank].value->value;
        count++;
      }
    }
    params[ECU_DEVICE_STEPPER_WRITE_PARAM_ENABLED].value = count > 0;
    params[ECU_DEVICE_STEPPER_WRITE_PARAM_ENABLED].valid = true;
    params[ECU_DEVICE_STEPPER_WRITE_PARAM_POS_TARGET].valid = count > 0;
    params[ECU_DEVICE_STEPPER_WRITE_PARAM_POS_TARGET].value = count ? sum / count : 0.0f;
  }
}

static void tps_influence(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *threshold = step->inputs[1].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ctx->calibration->calcdata.setup.idle.ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_TPS &&
      position->valid && threshold->valid) {
    if(threshold->value > 0.0f && position->value < threshold->value) {
      result.value = 1.0f - position->value / threshold->value;
    }
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

error_t calcdata_etc_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_etc;
  } while(0);

  return err;
}

error_t calcdata_stepper_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_stepper;
  } while(0);

  return err;
}

error_t calcdata_tps_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_tps;
  } while(0);

  return err;
}
