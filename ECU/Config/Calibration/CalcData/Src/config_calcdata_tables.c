/*
 * config_calcdata_tables.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "config_global.h"
#include "config_calcdata.h"

static const ecu_config_calcdata_tables_t ecu_calcdata_default_tables = {
    .common = {
        [CALCDATA_TABLE_IAT_ALPHA_CHARGE] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_16X16_2,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_11,
                .time = CALCDATA_DEPENDENCY_PREVIOUS
            },
        },
        [CALCDATA_TABLE_IAT_ALPHA_MAF] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_12,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_5,
                .time = CALCDATA_DEPENDENCY_PREVIOUS
            },
        },
        [CALCDATA_TABLE_IAT_DIRECT_INFLUENCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_13,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_4,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_VE_MAP] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_32X32_0,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_3,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_VE_TPS] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_32X32_1,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_4,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IGNITION_ADVANCE] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_32X32_2,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_32_5,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_AIR_TO_FUEL_RATIO] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_16X16_0,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_11,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_INJECTION_PHASE] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_16X16_1,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_11,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_14,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_INJECTION_PHASE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_15,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_16,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_0,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_17,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_18,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_19,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_20,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_55,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_COLD_INJ_CORR] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_21,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_COLD_INJ_TIME] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_22,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_23,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_24,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_25,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_26,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_TARGET_RPM] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_27,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_28,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_29,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_30,
            .interpolation_limit = false,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_31,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_54,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_33,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_34,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_35,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_36,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_37,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_38,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_39,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_40,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_41,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_42,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_43,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_44,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_45,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_46,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_47,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_BANK,
                    .bank = {
                        .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                        .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_32,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_STOPPED_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_48,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_0,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_RUNDOWN_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_FAILSAFE,
            .table_index = ECU_CONFIG_TABLE_NONE,
            .interpolation_limit = false,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
        },
        [CALCDATA_TABLE_ETC_STARTUP_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_49,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_IDLE_TARGET_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_50,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_RUNNING_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_2D,
            .table_index = ECU_CONFIG_TABLE_2D_16X16_3,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_0,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
            .axis_y = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_52,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_ETC_APS_IGNITION_CTRL] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_53,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_FAILSAFE,
            .table_index = ECU_CONFIG_TABLE_NONE,
            .interpolation_limit = false,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
        },
        [CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_56,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_57,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_58,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_GLOBAL,
                    .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_2,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_KNOCK_WINDOW_START] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_59,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
        [CALCDATA_TABLE_KNOCK_WINDOW_END] = {
            .type = CALCDATA_OUTPUT_TYPE_1D,
            .table_index = ECU_CONFIG_TABLE_1D_16_60,
            .interpolation_limit = true,
            .failsafe = {
                .value = 0.0f,
                .valid = false
            },
            .axis_x = {
                .parameter = {
                    .address = CALCDATA_ADDRESS_IO,
                    .io = {
                        .role = CALCDATA_IO_ROLE_CKP,
                        .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                        .read_write = ECU_COMMON_READ,
                        .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                    }
                },
                .table_index = ECU_CONFIG_TABLE_1D_16_1,
                .time = CALCDATA_DEPENDENCY_CURRENT
            },
        },
    },
    .banks = {
        [ECU_BANK_1] = {
            [CALCDATA_TABLE_BANK_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_16X16_12,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_11,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_BANK_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_16X16_14,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_11,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_BANK_2] = {
            [CALCDATA_TABLE_BANK_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_16X16_13,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_11,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_BANK_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_16X16_15,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_16_11,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
    },
    .cylinders = {
        [ECU_CYLINDER_1] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_0,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_8,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_2] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_1,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_9,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_3] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_2,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_10,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_4] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_3,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_11,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_5] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_4,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_12,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_6] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_5,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_13,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_7] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_6,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_14,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
        [ECU_CYLINDER_8] = {
            [CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_7,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
            [CALCDATA_TABLE_CYLINDER_FUEL_TRIM] = {
                .type = CALCDATA_OUTPUT_TYPE_2D,
                .table_index = ECU_CONFIG_TABLE_2D_8X8_15,
                .interpolation_limit = true,
                .failsafe = {
                    .value = 0.0f,
                    .valid = false
                },
                .axis_x = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_IO,
                        .io = {
                            .role = CALCDATA_IO_ROLE_CKP,
                            .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                            .read_write = ECU_COMMON_READ,
                            .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_0,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
                .axis_y = {
                    .parameter = {
                        .address = CALCDATA_ADDRESS_BANK,
                        .bank = {
                            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
                        }
                    },
                    .table_index = ECU_CONFIG_TABLE_1D_8_1,
                    .time = CALCDATA_DEPENDENCY_CURRENT
                },
            },
        },
    },
};

error_t ecu_calibration_calcdata_tables_get_default_config(ecu_config_calcdata_tables_t *tables)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(tables == NULL, err = E_PARAM);

    memcpy(tables, &ecu_calcdata_default_tables, sizeof(*tables));

  } while(0);

  return err;
}
