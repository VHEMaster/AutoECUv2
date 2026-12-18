/*
 * config_global.c
 *
 *  Created on: May 1, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "compiler.h"
#include "crc.h"
#include "flash.h"
#include "flash_memory_layout.h"
#include "config_extern.h"
#include "config_global.h"
#include "config_global_fsm.h"
#include "config_global_ipc.h"

#include "versioned_devices.h"
#include "versioned_modules.h"
#include "versioned_timings.h"
#include "versioned_comm.h"
#include "versioned_calibration.h"
#include "versioned_runtime.h"
#include "config_engine.h"

extern ecu_config_global_engine_t ecu_config_global_engine;
extern ecu_config_global_engine_double_t ecu_config_global_engine_double;

static ecu_config_global_runtime_ctx_t ecu_config_global_runtime_ctx = {0};

static const bool ecu_config_global_load_default_at_startup = false;

static const ecu_config_device_config_t ecu_config_global_flash_config = {
    .device_type = ECU_DEVICE_TYPE_FLASH,
    .instances_count = ECU_DEVICE_FLASH_MAX,
    .reset_func = (ecu_config_reset_func_t)ecu_devices_flash_reset,
};

static const ecu_config_device_config_t ecu_config_global_device_config[ECU_CONFIG_DEV_TYPE_ALL] = {
      [ECU_CONFIG_DEV_TYPE_FLEXIO] = {
          .device_type = ECU_DEVICE_TYPE_FLEXIO,
          .instances_count = ECU_DEVICE_FLEXIO_MAX,
          .configure_func = (ecu_config_configure_func_t)ecu_devices_flexio_configure,
          .reset_func = (ecu_config_reset_func_t)ecu_devices_flexio_reset,
          .generic = {
              .flash_section_type = FLASH_SECTION_TYPE_HW_FLEXIO,
              .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_devices_flexio_get_default_config,
              .data_ptr = &ecu_config_global_engine.devs.flexio[0],
              .data_size = sizeof(ecu_config_global_engine.devs.flexio[0]),
              .versions_count = FLEXIO_CONFIG_VERSION_MAX,
              .versions = {
                  [FLEXIO_CONFIG_VERSION_V1] = {
                      .version = FLEXIO_CONFIG_VERSION_V1,
                      .size = sizeof(l9966_config_v1_t),
                      .translate_func = NULL,
                  }
              },
          },
      },
      [ECU_CONFIG_DEV_TYPE_MOTOR] = {
          .device_type = ECU_DEVICE_TYPE_MOTOR,
          .instances_count = ECU_DEVICE_MOTOR_MAX,
          .configure_func = (ecu_config_configure_func_t)ecu_devices_motor_configure,
          .reset_func = (ecu_config_reset_func_t)ecu_devices_motor_reset,
          .generic = {
              .flash_section_type = FLASH_SECTION_TYPE_HW_MOTOR,
              .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_devices_motor_get_default_config,
              .data_ptr = &ecu_config_global_engine.devs.motor[0],
              .data_size = sizeof(ecu_config_global_engine.devs.motor[0]),
              .versions_count = MOTOR_CONFIG_VERSION_MAX,
              .versions = {
                  [MOTOR_CONFIG_VERSION_V1] = {
                      .version = MOTOR_CONFIG_VERSION_V1,
                      .size = sizeof(l9960_config_v1_t),
                      .translate_func = NULL,
                  }
              },
          },
      },
      [ECU_CONFIG_DEV_TYPE_STEPPER] = {
          .device_type = ECU_DEVICE_TYPE_STEPPER,
          .instances_count = ECU_DEVICE_STEPPER_MAX,
          .configure_func = (ecu_config_configure_func_t)ecu_devices_stepper_configure,
          .reset_func = (ecu_config_reset_func_t)ecu_devices_stepper_reset,
          .generic = {
              .flash_section_type = FLASH_SECTION_TYPE_HW_STEPPER,
              .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_devices_stepper_get_default_config,
              .data_ptr = &ecu_config_global_engine.devs.stepper[0],
              .data_size = sizeof(ecu_config_global_engine.devs.stepper[0]),
              .versions_count = STEPPER_CONFIG_VERSION_MAX,
              .versions = {
                  [STEPPER_CONFIG_VERSION_V1] = {
                      .version = STEPPER_CONFIG_VERSION_V1,
                      .size = sizeof(tle4729_config_v1_t),
                      .translate_func = NULL,
                  }
              },
          },
      },
      [ECU_CONFIG_DEV_TYPE_WBO2] = {
          .device_type = ECU_DEVICE_TYPE_WBO2,
          .instances_count = ECU_DEVICE_WBO2_MAX,
          .configure_func = (ecu_config_configure_func_t)ecu_devices_wbo2_configure,
          .reset_func = (ecu_config_reset_func_t)ecu_devices_wbo2_reset,
          .generic = {
              .flash_section_type = FLASH_SECTION_TYPE_HW_WBO2,
              .data_ptr = &ecu_config_global_engine.devs.wbo2[0],
              .data_size = sizeof(ecu_config_global_engine.devs.wbo2[0]),
              .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_devices_wbo2_get_default_config,
              .versions_count = WBO2_CONFIG_VERSION_MAX,
              .versions = {
                  [WBO2_CONFIG_VERSION_V1] = {
                      .version = WBO2_CONFIG_VERSION_V1,
                      .size = sizeof(cj125_config_v1_t),
                      .translate_func = NULL,
                  }
              },
          },
      },
      [ECU_CONFIG_DEV_TYPE_TCS] = {
          .device_type = ECU_DEVICE_TYPE_TCS,
          .instances_count = ECU_DEVICE_TCS_MAX,
          .configure_func = (ecu_config_configure_func_t)ecu_devices_tcs_configure,
          .reset_func = (ecu_config_reset_func_t)ecu_devices_tcs_reset,
          .generic = {
              .flash_section_type = FLASH_SECTION_TYPE_HW_TCS,
              .data_ptr = &ecu_config_global_engine.devs.tcs[0],
              .data_size = sizeof(ecu_config_global_engine.devs.tcs[0]),
              .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_devices_tcs_get_default_config,
              .versions_count = TCS_CONFIG_VERSION_MAX,
              .versions = {
                  [TCS_CONFIG_VERSION_V1] = {
                      .version = TCS_CONFIG_VERSION_V1,
                      .size = sizeof(max31855_config_v1_t),
                      .translate_func = NULL,
                  }
              },
          },
      },
};

static const ecu_config_device_config_t ecu_config_global_sensor_config[ECU_CONFIG_SENSOR_TYPE_ALL] = {
    [ECU_CONFIG_SENSOR_TYPE_CKP] = {
        .device_type = ECU_SENSOR_TYPE_CKP,
        .instances_count = ECU_SENSOR_CKP_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_ckp_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_ckp_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_CKP,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_ckp_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.ckp[0],
            .data_size = sizeof(ecu_config_global_engine.sens.ckp[0]),
            .versions_count = CKP_CONFIG_VERSION_MAX,
            .versions = {
                [CKP_CONFIG_VERSION_V1] = {
                    .version = CKP_CONFIG_VERSION_V1,
                    .size = sizeof(ckp_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_CMP] = {
        .device_type = ECU_SENSOR_TYPE_CMP,
        .instances_count = ECU_SENSOR_CMP_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_cmp_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_cmp_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_CMP,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_cmp_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.cmp[0],
            .data_size = sizeof(ecu_config_global_engine.sens.cmp[0]),
            .versions_count = CMP_CONFIG_VERSION_MAX,
            .versions = {
                [CMP_CONFIG_VERSION_V1] = {
                    .version = CMP_CONFIG_VERSION_V1,
                    .size = sizeof(cmp_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_EGT] = {
        .device_type = ECU_SENSOR_TYPE_EGT,
        .instances_count = ECU_SENSOR_EGT_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_egt_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_egt_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_EGT,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_egt_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.egt[0],
            .data_size = sizeof(ecu_config_global_engine.sens.egt[0]),
            .versions_count = EGT_CONFIG_VERSION_MAX,
            .versions = {
                [EGT_CONFIG_VERSION_V1] = {
                    .version = EGT_CONFIG_VERSION_V1,
                    .size = sizeof(egt_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_MAF] = {
        .device_type = ECU_SENSOR_TYPE_MAF,
        .instances_count = ECU_SENSOR_MAF_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_maf_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_maf_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_MAF,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_maf_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.maf[0],
            .data_size = sizeof(ecu_config_global_engine.sens.maf[0]),
            .versions_count = MAF_CONFIG_VERSION_MAX,
            .versions = {
                [MAF_CONFIG_VERSION_V1] = {
                    .version = MAF_CONFIG_VERSION_V1,
                    .size = sizeof(maf_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_TPS] = {
        .device_type = ECU_SENSOR_TYPE_TPS,
        .instances_count = ECU_SENSOR_TPS_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_tps_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_tps_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_TPS,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_tps_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.tps[0],
            .data_size = sizeof(ecu_config_global_engine.sens.tps[0]),
            .versions_count = TPS_CONFIG_VERSION_MAX,
            .versions = {
                [TPS_CONFIG_VERSION_V1] = {
                    .version = TPS_CONFIG_VERSION_V1,
                    .size = sizeof(tps_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_VSS] = {
        .device_type = ECU_SENSOR_TYPE_VSS,
        .instances_count = ECU_SENSOR_VSS_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_vss_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_vss_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_VSS,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_vss_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.vss[0],
            .data_size = sizeof(ecu_config_global_engine.sens.vss[0]),
            .versions_count = VSS_CONFIG_VERSION_MAX,
            .versions = {
                [VSS_CONFIG_VERSION_V1] = {
                    .version = VSS_CONFIG_VERSION_V1,
                    .size = sizeof(vss_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_APS] = {
        .device_type = ECU_SENSOR_TYPE_APS,
        .instances_count = ECU_SENSOR_APS_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_aps_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_aps_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_APS,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_aps_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.aps[0],
            .data_size = sizeof(ecu_config_global_engine.sens.aps[0]),
            .versions_count = APS_CONFIG_VERSION_MAX,
            .versions = {
                [APS_CONFIG_VERSION_V1] = {
                    .version = APS_CONFIG_VERSION_V1,
                    .size = sizeof(aps_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_PRESSURE] = {
        .device_type = ECU_SENSOR_TYPE_PRESSURE,
        .instances_count = ECU_SENSOR_PRESSURE_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_pressure_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_pressure_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_pressure_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.pressure[0],
            .data_size = sizeof(ecu_config_global_engine.sens.pressure[0]),
            .versions_count = PRESSURE_CONFIG_VERSION_MAX,
            .versions = {
                [PRESSURE_CONFIG_VERSION_V1] = {
                    .version = PRESSURE_CONFIG_VERSION_V1,
                    .size = sizeof(pressure_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_SENSOR_TYPE_TEMPERATURE] = {
        .device_type = ECU_SENSOR_TYPE_TEMPERATURE,
        .instances_count = ECU_SENSOR_TEMPERATURE_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_sensors_temperature_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_sensors_temperature_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_sensors_temperature_get_default_config,
            .data_ptr = &ecu_config_global_engine.sens.temperature[0],
            .data_size = sizeof(ecu_config_global_engine.sens.temperature[0]),
            .versions_count = TEMPERATURE_CONFIG_VERSION_MAX,
            .versions = {
                [TEMPERATURE_CONFIG_VERSION_V1] = {
                    .version = TEMPERATURE_CONFIG_VERSION_V1,
                    .size = sizeof(temperature_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
};

static const ecu_config_device_config_t ecu_config_global_module_config[ECU_CONFIG_MODULE_TYPE_ALL] = {
    [ECU_CONFIG_MODULE_TYPE_ETC] = {
        .device_type = ECU_MODULE_TYPE_ETC,
        .instances_count = ECU_MODULE_ETC_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_etc_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_etc_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_ETC,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_etc_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.etc[0],
            .data_size = sizeof(ecu_config_global_engine.modules.etc[0]),
            .versions_count = ETC_CONFIG_VERSION_MAX,
            .versions = {
                [ETC_CONFIG_VERSION_V1] = {
                    .version = ETC_CONFIG_VERSION_V1,
                    .size = sizeof(etc_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_VVT] = {
        .device_type = ECU_MODULE_TYPE_VVT,
        .instances_count = ECU_MODULE_VVT_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_vvt_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_vvt_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_VVT,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_vvt_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.vvt[0],
            .data_size = sizeof(ecu_config_global_engine.modules.vvt[0]),
            .versions_count = VVT_CONFIG_VERSION_MAX,
            .versions = {
                [VVT_CONFIG_VERSION_V1] = {
                    .version = VVT_CONFIG_VERSION_V1,
                    .size = sizeof(vvt_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_GENERAL_INPUT] = {
        .device_type = ECU_MODULE_TYPE_GENERAL_INPUT,
        .instances_count = ECU_MODULE_GENERAL_INPUT_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_general_input_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_general_input_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_GENERAL_INPUT,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_general_input_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.general_input[0],
            .data_size = sizeof(ecu_config_global_engine.modules.general_input[0]),
            .versions_count = GENERAL_INPUT_CONFIG_VERSION_MAX,
            .versions = {
                [GENERAL_INPUT_CONFIG_VERSION_V1] = {
                    .version = GENERAL_INPUT_CONFIG_VERSION_V1,
                    .size = sizeof(general_input_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_GENERAL_OUTPUT] = {
        .device_type = ECU_MODULE_TYPE_GENERAL_OUTPUT,
        .instances_count = ECU_MODULE_GENERAL_OUTPUT_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_general_output_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_general_output_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_GENERAL_OUTPUT,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_general_output_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.general_output[0],
            .data_size = sizeof(ecu_config_global_engine.modules.general_output[0]),
            .versions_count = GENERAL_OUTPUT_CONFIG_VERSION_MAX,
            .versions = {
                [GENERAL_OUTPUT_CONFIG_VERSION_V1] = {
                    .version = GENERAL_OUTPUT_CONFIG_VERSION_V1,
                    .size = sizeof(general_output_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_FUELPUMP] = {
        .device_type = ECU_MODULE_TYPE_FUELPUMP,
        .instances_count = ECU_MODULE_FUELPUMP_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_fuelpump_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_fuelpump_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_FUELPUMP,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_fuelpump_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.fuelpump[0],
            .data_size = sizeof(ecu_config_global_engine.modules.fuelpump[0]),
            .versions_count = FUELPUMP_CONFIG_VERSION_MAX,
            .versions = {
                [FUELPUMP_CONFIG_VERSION_V1] = {
                    .version = FUELPUMP_CONFIG_VERSION_V1,
                    .size = sizeof(fuelpump_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_COOLINGFAN] = {
        .device_type = ECU_MODULE_TYPE_COOLINGFAN,
        .instances_count = ECU_MODULE_COOLINGFAN_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_coolingfan_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_coolingfan_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_COOLINGFAN,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_coolingfan_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.coolingfan[0],
            .data_size = sizeof(ecu_config_global_engine.modules.coolingfan[0]),
            .versions_count = COOLINGFAN_CONFIG_VERSION_MAX,
            .versions = {
                [COOLINGFAN_CONFIG_VERSION_V1] = {
                    .version = COOLINGFAN_CONFIG_VERSION_V1,
                    .size = sizeof(coolingfan_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_IGNPOWER] = {
        .device_type = ECU_MODULE_TYPE_IGNPOWER,
        .instances_count = ECU_MODULE_IGNPOWER_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_ignpower_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_ignpower_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_IGNPOWER,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_ignpower_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.ignpower[0],
            .data_size = sizeof(ecu_config_global_engine.modules.ignpower[0]),
            .versions_count = IGNPOWER_CONFIG_VERSION_MAX,
            .versions = {
                [IGNPOWER_CONFIG_VERSION_V1] = {
                    .version = IGNPOWER_CONFIG_VERSION_V1,
                    .size = sizeof(ignpower_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_INDICATION] = {
        .device_type = ECU_MODULE_TYPE_INDICATION,
        .instances_count = ECU_MODULE_INDICATION_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_indication_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_indication_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_INDICATION,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_indication_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.indication[0],
            .data_size = sizeof(ecu_config_global_engine.modules.indication[0]),
            .versions_count = INDICATION_CONFIG_VERSION_MAX,
            .versions = {
                [INDICATION_CONFIG_VERSION_V1] = {
                    .version = INDICATION_CONFIG_VERSION_V1,
                    .size = sizeof(indication_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_MODULE_TYPE_WGCV] = {
        .device_type = ECU_MODULE_TYPE_WGCV,
        .instances_count = ECU_MODULE_WGCV_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_modules_wgcv_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_modules_wgcv_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_MODULE_WGCV,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_modules_wgcv_get_default_config,
            .data_ptr = &ecu_config_global_engine.modules.wgcv[0],
            .data_size = sizeof(ecu_config_global_engine.modules.wgcv[0]),
            .versions_count = WGCV_CONFIG_VERSION_MAX,
            .versions = {
                [WGCV_CONFIG_VERSION_V1] = {
                    .version = WGCV_CONFIG_VERSION_V1,
                    .size = sizeof(wgcv_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
};

static const ecu_config_device_config_t ecu_config_global_timing_config[ECU_CONFIG_TIMING_TYPE_ALL] = {
    {
        .device_type = ECU_TIMING_TYPE_BASE,
        .instances_count = ECU_TIMING_BASE_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_timings_base_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_timings_base_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_TIMING_BASE,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_timings_base_get_default_config,
            .data_ptr = &ecu_config_global_engine.timings.base[0],
            .data_size = sizeof(ecu_config_global_engine.timings.base[0]),
            .versions_count = TIMING_BASE_CONFIG_VERSION_MAX,
            .versions = {
                [TIMING_BASE_CONFIG_VERSION_V1] = {
                    .version = TIMING_BASE_CONFIG_VERSION_V1,
                    .size = sizeof(timing_base_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    }, //ECU_CONFIG_TIMING_TYPE_BASE
    [ECU_CONFIG_TIMING_TYPE_IGNITION] = {
        .device_type = ECU_TIMING_TYPE_IGNITION,
        .instances_count = ECU_TIMING_IGNITION_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_timings_ignition_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_timings_ignition_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_TIMING_IGNITION,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_timings_ignition_get_default_config,
            .data_ptr = &ecu_config_global_engine.timings.ignition[0],
            .data_size = sizeof(ecu_config_global_engine.timings.ignition[0]),
            .versions_count = IGNITION_CONFIG_VERSION_MAX,
            .versions = {
                [IGNITION_CONFIG_VERSION_V1] = {
                    .version = IGNITION_CONFIG_VERSION_V1,
                    .size = sizeof(ignition_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_TIMING_TYPE_INJECTION] = {
        .device_type = ECU_TIMING_TYPE_INJECTION,
        .instances_count = ECU_TIMING_INJECTION_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_timings_injection_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_timings_injection_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_TIMING_INJECTION,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_timings_injection_get_default_config,
            .data_ptr = &ecu_config_global_engine.timings.injection[0],
            .data_size = sizeof(ecu_config_global_engine.timings.injection[0]),
            .versions_count = INJECTION_CONFIG_VERSION_MAX,
            .versions = {
                [INJECTION_CONFIG_VERSION_V1] = {
                    .version = INJECTION_CONFIG_VERSION_V1,
                    .size = sizeof(injection_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_TIMING_TYPE_CYBALANCE] = {
        .device_type = ECU_TIMING_TYPE_CYBALANCE,
        .instances_count = ECU_TIMING_CYBALANCE_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_timings_cybalance_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_timings_cybalance_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_TIMING_CYBALANCE,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_timings_cybalance_get_default_config,
            .data_ptr = &ecu_config_global_engine.timings.cybalance[0],
            .data_size = sizeof(ecu_config_global_engine.timings.cybalance[0]),
            .versions_count = CYBALANCE_CONFIG_VERSION_MAX,
            .versions = {
                [CYBALANCE_CONFIG_VERSION_V1] = {
                    .version = CYBALANCE_CONFIG_VERSION_V1,
                    .size = sizeof(cybalance_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
    [ECU_CONFIG_TIMING_TYPE_KNOCKWINDOW] = {
        .device_type = ECU_TIMING_TYPE_KNOCKWINDOW,
        .instances_count = ECU_TIMING_KNOCKWINDOW_MAX,
        .configure_func = (ecu_config_configure_func_t)ecu_timings_knockwindow_configure,
        .reset_func = (ecu_config_reset_func_t)ecu_timings_knockwindow_reset,
        .generic = {
            .flash_section_type = FLASH_SECTION_TYPE_TIMING_KNOCKWINDOW,
            .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_timings_knockwindow_get_default_config,
            .data_ptr = &ecu_config_global_engine.timings.knockwindow[0],
            .data_size = sizeof(ecu_config_global_engine.timings.knockwindow[0]),
            .versions_count = KNOCKWINDOW_CONFIG_VERSION_MAX,
            .versions = {
                [KNOCKWINDOW_CONFIG_VERSION_V1] = {
                    .version = KNOCKWINDOW_CONFIG_VERSION_V1,
                    .size = sizeof(knockwindow_config_v1_t),
                    .translate_func = NULL,
                }
            },
        },
    },
};

static const ecu_config_generic_config_t ecu_config_global_calibration_config[ECU_CONFIG_CALIB_TYPE_ALL] = {
    [ECU_CONFIG_CALIB_TYPE_ID] = {
        .flash_section_type = FLASH_SECTION_TYPE_ID,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_id_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.id,
        .data_size = sizeof(ecu_config_global_engine.calibration.id),
        .versions_count = ECU_CONFIG_DATA_ID_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_DATA_ID_VERSION_V1] = {
                .version = ECU_CONFIG_DATA_ID_VERSION_V1,
                .size = sizeof(ecu_config_data_identification_v1_t),
                .translate_func = NULL,
            }
        },
    },
    [ECU_CONFIG_CALIB_TYPE_IO] = {
        .flash_section_type = FLASH_SECTION_TYPE_CALIBRATION_IO,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_io_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.io,
        .data_size = sizeof(ecu_config_global_engine.calibration.io),
        .versions_count = ECU_CONFIG_IO_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_IO_VERSION_V1] = {
                .version = ECU_CONFIG_IO_VERSION_V1,
                .size = sizeof(ecu_config_io_v1_t),
                .translate_func = NULL,
            }
        },
    },
    [ECU_CONFIG_CALIB_TYPE_POWERMODING] = {
        .flash_section_type = FLASH_SECTION_TYPE_CALIBRATION_POWERMODING,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_powermoding_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.powermoding,
        .data_size = sizeof(ecu_config_global_engine.calibration.powermoding),
        .versions_count = ECU_CONFIG_POWERMODING_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_POWERMODING_VERSION_V1] = {
                .version = ECU_CONFIG_POWERMODING_VERSION_V1,
                .size = sizeof(ecu_config_powermoding_v1_t),
                .translate_func = NULL,
            }
        },
    },
    [ECU_CONFIG_CALIB_TYPE_CYLINDERS] = {
        .flash_section_type = FLASH_SECTION_TYPE_CALIBRATION_CYLINDERS,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_cylinders_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.cylinders,
        .data_size = sizeof(ecu_config_global_engine.calibration.cylinders),
        .versions_count = ECU_CONFIG_CYLINDERS_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_CYLINDERS_VERSION_V1] = {
                .version = ECU_CONFIG_CYLINDERS_VERSION_V1,
                .size = sizeof(ecu_config_cylinders_v1_t),
                .translate_func = NULL,
            }
        },
    },
    [ECU_CONFIG_CALIB_TYPE_CALCDATA] = {
        .flash_section_type = FLASH_SECTION_TYPE_CALIBRATION_CALCDATA,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_calcdata_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.calcdata,
        .data_size = sizeof(ecu_config_global_engine.calibration.calcdata),
        .versions_count = ECU_CONFIG_CALCDATA_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_CALCDATA_VERSION_V1] = {
                .version = ECU_CONFIG_CALCDATA_VERSION_V1,
                .size = sizeof(ecu_config_calcdata_v1_t),
                .translate_func = NULL,
            }
        },
    },
    [ECU_CONFIG_CALIB_TYPE_TABLES] = {
        .flash_section_type = FLASH_SECTION_TYPE_CALIBRATION_TABLES,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_calibration_tables_get_default_config,
        .data_ptr = &ecu_config_global_engine.calibration.tables,
        .data_size = sizeof(ecu_config_global_engine.calibration.tables),
        .versions_count = ECU_CONFIG_TABLES_VERSION_MAX,
        .versions = {
            [ECU_CONFIG_TABLES_VERSION_V1] = {
                .version = ECU_CONFIG_TABLES_VERSION_V1,
                .size = sizeof(ecu_config_tables_v1_t),
                .translate_func = NULL,
            }
        },
    },
};

static const ecu_config_generic_config_t ecu_config_global_runtimes_config[ECU_CONFIG_RUNTIME_TYPE_ALL] = {
    [ECU_CONFIG_RUNTIME_TYPE_CORRECTIONS] = {
        .flash_section_type = FLASH_SECTION_TYPE_RUNTIME_CORRECTIONS,
        .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)NULL,
        .data_ptr = &ecu_config_global_engine.runtime.corrections,
        .double_data_ptr = &ecu_config_global_engine_double.runtime.corrections,
        .data_size = sizeof(ecu_config_global_engine.runtime.corrections),
        .versions_count = CORRECTIONS_CONFIG_VERSION_MAX,
        .versions = {
            [CORRECTIONS_CONFIG_VERSION_V1] = {
                .version = CORRECTIONS_CONFIG_VERSION_V1,
                .size = sizeof(ecu_config_corrections_v1_t),
                .translate_func = NULL,
            }
        },
    },
};

static const ecu_config_device_config_t ecu_config_global_comms_config[ECU_CONFIG_COMM_TYPE_ALL] = {
    [ECU_CONFIG_COMM_TYPE_CAN] = {
      .device_type = ECU_COMM_TYPE_CAN,
      .instances_count = ECU_COMM_CAN_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_can_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_can_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_CAN,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_can_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.can[0],
          .data_size = sizeof(ecu_config_global_engine.comm.can[0]),
          .versions_count = CAN_CONFIG_VERSION_MAX,
          .versions = {
              [ISOTP_CONFIG_VERSION_V1] = {
                  .version = ISOTP_CONFIG_VERSION_V1,
                  .size = sizeof(can_config_v1_t),
                  .translate_func = NULL,
              }
          },
      },
    },
    [ECU_CONFIG_COMM_TYPE_KWP] = {
      .device_type = ECU_COMM_TYPE_KWP,
      .instances_count = ECU_COMM_KWP_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_kwp_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_kwp_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_KWP,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_kwp_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.kwp[0],
          .data_size = sizeof(ecu_config_global_engine.comm.kwp[0]),
          .versions_count = KWP_CONFIG_VERSION_MAX,
          .versions = {
              [KWP_CONFIG_VERSION_V1] = {
                  .version = KWP_CONFIG_VERSION_V1,
                  .size = sizeof(kwp_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_ISOTP] = {
      .device_type = ECU_COMM_TYPE_ISOTP,
      .instances_count = ECU_COMM_ISOTP_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_isotp_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_isotp_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_ISOTP,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_isotp_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.isotp[0],
          .data_size = sizeof(ecu_config_global_engine.comm.isotp[0]),
          .versions_count = ISOTP_CONFIG_VERSION_MAX,
          .versions = {
              [ISOTP_CONFIG_VERSION_V1] = {
                  .version = ISOTP_CONFIG_VERSION_V1,
                  .size = sizeof(isotp_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_UDS] = {
      .device_type = ECU_COMM_TYPE_UDS,
      .instances_count = ECU_COMM_UDS_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_uds_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_uds_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_UDS,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_uds_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.uds[0],
          .data_size = sizeof(ecu_config_global_engine.comm.uds[0]),
          .versions_count = UDS_CONFIG_VERSION_MAX,
          .versions = {
              [UDS_CONFIG_VERSION_V1] = {
                  .version = UDS_CONFIG_VERSION_V1,
                  .size = sizeof(uds_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_OBD2] = {
      .device_type = ECU_COMM_TYPE_OBD2,
      .instances_count = ECU_COMM_OBD2_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_obd2_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_obd2_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_OBD2,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_obd2_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.obd2[0],
          .data_size = sizeof(ecu_config_global_engine.comm.obd2[0]),
          .versions_count = OBD2_CONFIG_VERSION_MAX,
          .versions = {
              [OBD2_CONFIG_VERSION_V1] = {
                  .version = OBD2_CONFIG_VERSION_V1,
                  .size = sizeof(obd2_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_ROUTER] = {
      .device_type = ECU_COMM_TYPE_ROUTER,
      .instances_count = ECU_COMM_ROUTER_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_router_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_router_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_ROUTER,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_router_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.router[0],
          .data_size = sizeof(ecu_config_global_engine.comm.router[0]),
          .versions_count = ROUTER_CONFIG_VERSION_MAX,
          .versions = {
              [ROUTER_CONFIG_VERSION_V1] = {
                  .version = ROUTER_CONFIG_VERSION_V1,
                  .size = sizeof(router_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_SIGNALS] = {
      .device_type = ECU_COMM_TYPE_SIGNALS,
      .instances_count = ECU_COMM_SIGNALS_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_signals_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_signals_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_SIGNALS,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_signals_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.signals[0],
          .data_size = sizeof(ecu_config_global_engine.comm.signals[0]),
          .versions_count = SIGNALS_CONFIG_VERSION_MAX,
          .versions = {
              [SIGNALS_CONFIG_VERSION_V1] = {
                  .version = SIGNALS_CONFIG_VERSION_V1,
                  .size = sizeof(signals_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_RS422] = {
      .device_type = ECU_COMM_TYPE_RS422,
      .instances_count = ECU_COMM_RS422_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_rs422_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_rs422_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_RS422,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_rs422_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.rs422[0],
          .data_size = sizeof(ecu_config_global_engine.comm.rs422[0]),
          .versions_count = RS422_CONFIG_VERSION_MAX,
          .versions = {
              [RS422_CONFIG_VERSION_V1] = {
                  .version = RS422_CONFIG_VERSION_V1,
                  .size = sizeof(rs422_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_LWIPDRV] = {
      .device_type = ECU_COMM_TYPE_LWIPDRV,
      .instances_count = ECU_COMM_LWIPDRV_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_lwipdrv_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_lwipdrv_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_LWIPDRV,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_lwipdrv_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.lwipdrv[0],
          .data_size = sizeof(ecu_config_global_engine.comm.lwipdrv[0]),
          .versions_count = LWIPDRV_CONFIG_VERSION_MAX,
          .versions = {
              [LWIPDRV_CONFIG_VERSION_V1] = {
                  .version = LWIPDRV_CONFIG_VERSION_V1,
                  .size = sizeof(lwipdrv_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    [ECU_CONFIG_COMM_TYPE_DOIP] = {
      .device_type = ECU_COMM_TYPE_DOIP,
      .instances_count = ECU_COMM_DOIP_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_doip_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_doip_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_DOIP,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_doip_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.doip[0],
          .data_size = sizeof(ecu_config_global_engine.comm.doip[0]),
          .versions_count = DOIP_CONFIG_VERSION_MAX,
          .versions = {
              [DOIP_CONFIG_VERSION_V1] = {
                  .version = DOIP_CONFIG_VERSION_V1,
                  .size = sizeof(doip_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
    {
      .device_type = ECU_COMM_TYPE_USB,
      .instances_count = ECU_COMM_USB_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_usb_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_usb_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_USB,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_usb_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.usb[0],
          .data_size = sizeof(ecu_config_global_engine.comm.usb[0]),
          .versions_count = USB_CONFIG_VERSION_MAX,
          .versions = {
              {
                  .version = USB_CONFIG_VERSION_V1,
                  .size = sizeof(usb_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    }, //ECU_CONFIG_COMM_TYPE_USB
    [ECU_CONFIG_COMM_TYPE_TUNERSTUDIO] = {
      .device_type = ECU_COMM_TYPE_TUNERSTUDIO,
      .instances_count = ECU_COMM_TUNERSTUDIO_MAX,
      .configure_func = (ecu_config_configure_func_t)ecu_comm_tunerstudio_configure,
      .reset_func = (ecu_config_reset_func_t)ecu_comm_tunerstudio_reset,
      .generic = {
          .flash_section_type = FLASH_SECTION_TYPE_COMM_TUNERSTUDIO,
          .get_default_cfg_func = (ecu_config_get_default_cfg_func_t)ecu_comm_tunerstudio_get_default_config,
          .data_ptr = &ecu_config_global_engine.comm.tunerstudio[0],
          .data_size = sizeof(ecu_config_global_engine.comm.tunerstudio[0]),
          .versions_count = TUNERSTUDIO_CONFIG_VERSION_MAX,
          .versions = {
              [TUNERSTUDIO_CONFIG_VERSION_V1] = {
                  .version = TUNERSTUDIO_CONFIG_VERSION_V1,
                  .size = sizeof(tunerstudio_config_v1_t),
                  .translate_func = NULL,
              }
          },
      }
    },
};

static ecu_config_executive_ctx_t ecu_config_global_flash_ctx;
static ecu_config_executive_ctx_t ecu_config_global_device_ctx[ECU_CONFIG_DEV_TYPE_ALL];
static ecu_config_executive_ctx_t ecu_config_global_sensor_ctx[ECU_CONFIG_SENSOR_TYPE_ALL];
static ecu_config_executive_ctx_t ecu_config_global_module_ctx[ECU_CONFIG_MODULE_TYPE_ALL];
static ecu_config_executive_ctx_t ecu_config_global_timing_ctx[ECU_CONFIG_TIMING_TYPE_ALL];
static ecu_config_generic_ctx_t ecu_config_global_calibration_ctx[ECU_CONFIG_CALIB_TYPE_ALL];
static ecu_config_generic_ctx_t ecu_config_global_runtimes_ctx[ECU_CONFIG_RUNTIME_TYPE_ALL];
static ecu_config_executive_ctx_t ecu_config_global_comms_ctx[ECU_CONFIG_COMM_TYPE_ALL];

static void ecu_config_dma_clpt_cb(MDMA_HandleTypeDef *hdma)
{
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  if(ctx->hdma == hdma) {
    ctx->dma_errode = E_OK;
  }
}

static void ecu_config_dma_err_cb(MDMA_HandleTypeDef *hdma)
{
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  if(ctx->hdma == hdma) {
    ctx->dma_errode = E_IO;
  }
}

static void ecu_config_dma_abort_cb(MDMA_HandleTypeDef *hdma)
{
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  if(ctx->hdma == hdma) {
    ctx->dma_errode = E_ABORTED;
  }
}

error_t ecu_config_global_init(void)
{
  error_t err = E_OK;
  HAL_StatusTypeDef status;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;
  const flash_mem_layout_section_info_t *section_info;

  do {
    memset(&ecu_config_global_runtime_ctx, 0u, sizeof(ecu_config_global_runtime_ctx));
    memset(&ecu_config_global_engine, 0u, sizeof(ecu_config_global_engine));

    err = crc_init();
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    err = flash_init();
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    ctx->flash_config = &ecu_config_global_flash_config;
    ctx->flash_ctx = &ecu_config_global_flash_ctx;

    ctx->devices_count = ITEMSOF(ecu_config_global_device_config);
    ctx->devices_config = ecu_config_global_device_config;
    ctx->devices_ctx = ecu_config_global_device_ctx;

    ctx->sensors_count = ITEMSOF(ecu_config_global_sensor_config);
    ctx->sensors_config = ecu_config_global_sensor_config;
    ctx->sensors_ctx = ecu_config_global_sensor_ctx;

    ctx->modules_count = ITEMSOF(ecu_config_global_module_config);
    ctx->modules_config = ecu_config_global_module_config;
    ctx->modules_ctx = ecu_config_global_module_ctx;

    ctx->timings_count = ITEMSOF(ecu_config_global_timing_config);
    ctx->timings_config = ecu_config_global_timing_config;
    ctx->timings_ctx = ecu_config_global_timing_ctx;

    ctx->calibrations_count = ITEMSOF(ecu_config_global_calibration_config);
    ctx->calibrations_config = ecu_config_global_calibration_config;
    ctx->calibrations_ctx = ecu_config_global_calibration_ctx;

    ctx->runtimes_count = ITEMSOF(ecu_config_global_runtimes_config);
    ctx->runtimes_config = ecu_config_global_runtimes_config;
    ctx->runtimes_ctx = ecu_config_global_runtimes_ctx;

    ctx->comms_count = ITEMSOF(ecu_config_global_comms_config);
    ctx->comms_config = ecu_config_global_comms_config;
    ctx->comms_ctx = ecu_config_global_comms_ctx;

    for(int c = 0; c < ctx->devices_count; c++) {
      ctx->devices_ctx[c].config = &ctx->devices_config[c];
      for(int i = 0; i < ctx->devices_config[c].instances_count; i++) {
        err = flash_mem_layout_get_section_info(&section_info, ctx->devices_config[c].generic.flash_section_type, i);
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
        BREAK_IF_ACTION(ctx->devices_config[c].generic.versions_count == 0, err = E_INVALACT);
        BREAK_IF_ACTION((ctx->devices_config[c].generic.data_size & 0x1F) != 0, err = E_INVALACT);
        BREAK_IF_ACTION(ctx->devices_config[c].generic.data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

        if(ctx->devices_config[c].generic.get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
          err = ctx->devices_config[c].generic.get_default_cfg_func(i, ctx->devices_config[c].generic.data_ptr + ctx->devices_config[c].generic.data_size * i);
        } else {
          memset(ctx->devices_config[c].generic.data_ptr + ctx->devices_config[c].generic.data_size * i,
              0u, ctx->devices_config[c].generic.data_size);
        }
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      }
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int c = 0; c < ctx->sensors_count; c++) {
      ctx->sensors_ctx[c].config = &ctx->sensors_config[c];
      for(int i = 0; i < ctx->sensors_config[c].instances_count; i++) {
        err = flash_mem_layout_get_section_info(&section_info, ctx->sensors_config[c].generic.flash_section_type, i);
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
        BREAK_IF_ACTION(ctx->sensors_config[c].generic.versions_count == 0, err = E_INVALACT);
        BREAK_IF_ACTION((ctx->sensors_config[c].generic.data_size & 0x1F) != 0, err = E_INVALACT);
        BREAK_IF_ACTION(ctx->sensors_config[c].generic.data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

        if(ctx->sensors_config[c].generic.get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
          err = ctx->sensors_config[c].generic.get_default_cfg_func(i, ctx->sensors_config[c].generic.data_ptr + ctx->sensors_config[c].generic.data_size * i);
        } else {
          memset(ctx->sensors_config[c].generic.data_ptr + ctx->sensors_config[c].generic.data_size * i,
              0u, ctx->sensors_config[c].generic.data_size);
        }
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      }
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int c = 0; c < ctx->modules_count; c++) {
      ctx->modules_ctx[c].config = &ctx->modules_config[c];
      for(int i = 0; i < ctx->modules_config[c].instances_count; i++) {
        err = flash_mem_layout_get_section_info(&section_info, ctx->modules_config[c].generic.flash_section_type, i);
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
        BREAK_IF_ACTION(ctx->modules_config[c].generic.versions_count == 0, err = E_INVALACT);
        BREAK_IF_ACTION((ctx->modules_config[c].generic.data_size & 0x1F) != 0, err = E_INVALACT);
        BREAK_IF_ACTION(ctx->modules_config[c].generic.data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

        if(ctx->modules_config[c].generic.get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
          err = ctx->modules_config[c].generic.get_default_cfg_func(i, ctx->modules_config[c].generic.data_ptr + ctx->modules_config[c].generic.data_size * i);
        } else {
          memset(ctx->modules_config[c].generic.data_ptr + ctx->modules_config[c].generic.data_size * i,
              0u, ctx->modules_config[c].generic.data_size);
        }
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      }
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int c = 0; c < ctx->timings_count; c++) {
      ctx->timings_ctx[c].config = &ctx->timings_config[c];
      for(int i = 0; i < ctx->timings_config[c].instances_count; i++) {
        err = flash_mem_layout_get_section_info(&section_info, ctx->timings_config[c].generic.flash_section_type, i);
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
        BREAK_IF_ACTION(ctx->timings_config[c].generic.versions_count == 0, err = E_INVALACT);
        BREAK_IF_ACTION((ctx->timings_config[c].generic.data_size & 0x1F) != 0, err = E_INVALACT);
        BREAK_IF_ACTION(ctx->timings_config[c].generic.data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

        if(ctx->timings_config[c].generic.get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
          err = ctx->timings_config[c].generic.get_default_cfg_func(i, ctx->timings_config[c].generic.data_ptr + ctx->timings_config[c].generic.data_size * i);
        } else {
          memset(ctx->timings_config[c].generic.data_ptr + ctx->timings_config[c].generic.data_size * i,
              0u, ctx->timings_config[c].generic.data_size);
        }
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      }
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int c = 0; c < ctx->calibrations_count; c++) {
      ctx->calibrations_ctx[c].config = &ctx->calibrations_config[c];
      err = flash_mem_layout_get_section_info(&section_info, ctx->calibrations_config[c].flash_section_type, 0);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      BREAK_IF_ACTION(ctx->calibrations_config[c].versions_count == 0, err = E_INVALACT);
      BREAK_IF_ACTION((ctx->calibrations_config[c].data_size & 0x1F) != 0, err = E_INVALACT);
      BREAK_IF_ACTION(ctx->calibrations_config[c].data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

      if(ctx->calibrations_config[c].get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
        err = ctx->calibrations_config[c].get_default_cfg_func(0, ctx->calibrations_config[c].data_ptr);
      } else {
        memset(ctx->calibrations_config[c].data_ptr,
            0u, ctx->calibrations_config[c].data_size);
      }
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int c = 0; c < ctx->runtimes_count; c++) {
      ctx->runtimes_ctx[c].config = &ctx->runtimes_config[c];
      err = flash_mem_layout_get_section_info(&section_info, ctx->runtimes_config[c].flash_section_type, 0);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      BREAK_IF_ACTION(ctx->runtimes_config[c].versions_count == 0, err = E_INVALACT);
      BREAK_IF_ACTION((ctx->runtimes_config[c].data_size & 0x1F) != 0, err = E_INVALACT);
      BREAK_IF_ACTION(ctx->runtimes_config[c].data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

      if(ctx->runtimes_config[c].get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
        err = ctx->runtimes_config[c].get_default_cfg_func(0, ctx->runtimes_config[c].data_ptr);
      } else {
        memset(ctx->runtimes_config[c].data_ptr,
            0u, ctx->runtimes_config[c].data_size);
      }
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF(err != E_OK);

    for(int c = 0; c < ctx->comms_count; c++) {
      ctx->comms_ctx[c].config = &ctx->comms_config[c];
      for(int i = 0; i < ctx->comms_config[c].instances_count; i++) {
        err = flash_mem_layout_get_section_info(&section_info, ctx->comms_config[c].generic.flash_section_type, i);
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
        BREAK_IF_ACTION(ctx->comms_config[c].generic.versions_count == 0, err = E_INVALACT);
        BREAK_IF_ACTION((ctx->comms_config[c].generic.data_size & 0x1F) != 0, err = E_INVALACT);
        BREAK_IF_ACTION(ctx->comms_config[c].generic.data_size > section_info->section_length - ECU_FLASH_SECTION_HEADER_LENGTH, err = E_INVALACT);

        if(ctx->comms_config[c].generic.get_default_cfg_func != NULL && ecu_config_global_load_default_at_startup) {
          err = ctx->comms_config[c].generic.get_default_cfg_func(i, ctx->comms_config[c].generic.data_ptr + ctx->comms_config[c].generic.data_size * i);
        } else {
          memset(ctx->comms_config[c].generic.data_ptr + ctx->comms_config[c].generic.data_size * i,
              0u, ctx->comms_config[c].generic.data_size);
        }
        BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      }
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));


    ctx->op_req_type = ECU_CONFIG_TYPE_MAX;

    ctx->hdma = &hmdma_memtomem_stream2;

    ctx->hdma->Init.Request = MDMA_REQUEST_SW;
    ctx->hdma->Init.TransferTriggerMode = MDMA_FULL_TRANSFER;
    ctx->hdma->Init.SourceInc = MDMA_SRC_INC_WORD;
    ctx->hdma->Init.DestinationInc = MDMA_DEST_INC_WORD;
    ctx->hdma->Init.SourceDataSize = MDMA_SRC_DATASIZE_WORD;
    ctx->hdma->Init.DestDataSize = MDMA_DEST_DATASIZE_WORD;

    status = HAL_MDMA_Init(ctx->hdma);
    BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);

    status = HAL_MDMA_RegisterCallback(ctx->hdma, HAL_MDMA_XFER_CPLT_CB_ID, ecu_config_dma_clpt_cb);
    BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);
    status = HAL_MDMA_RegisterCallback(ctx->hdma, HAL_MDMA_XFER_ERROR_CB_ID, ecu_config_dma_err_cb);
    BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);
    status = HAL_MDMA_RegisterCallback(ctx->hdma, HAL_MDMA_XFER_ABORT_CB_ID, ecu_config_dma_abort_cb);
    BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);

    err = ecu_config_global_ipc_init(ctx);
    BREAK_IF(err != E_OK);

    ctx->global_ready = true;
  } while(0);

  return err;
}

void ecu_config_global_loop_main(void)
{

}

void ecu_config_global_loop_slow(void)
{

}

ITCM_FUNC void ecu_config_global_loop_fast(void)
{
  error_t err = E_OK;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  if(ctx->global_ready) {
    err = ecu_config_global_fsm(ctx);
    if(err != E_OK && err != E_AGAIN) {
      //TODO: set error in future
    }
  }

  if(ctx->flash_initialized) {
    flash_loop_fast();
  }
}

error_t ecu_config_global_flash_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_FLASH_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_FLASH_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_devices_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_DEVICE_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_DEVICE_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_sensors_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_SENSOR_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_SENSOR_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_modules_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_MODULE_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_MODULE_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_timings_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_TIMING_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_TIMING_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_comm_initialize(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_COMM_INIT, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_COMM_INIT;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_flash_erase(void)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE && ctx->process_type != ECU_CONFIG_PROCESS_TYPE_FLASH_ERASE, err = E_INVALACT);

    if(ctx->process_type == ECU_CONFIG_PROCESS_TYPE_NONE) {
      ctx->process_type = ECU_CONFIG_PROCESS_TYPE_FLASH_ERASE;
      ctx->process_result = E_AGAIN;
    } else {
      if(ctx->process_result != E_AGAIN) {
        err = ctx->process_result;
        ctx->process_type = ECU_CONFIG_PROCESS_TYPE_NONE;
      }
    }
  } while(0);

  return err;
}

error_t ecu_config_global_operation(ecu_config_op_t op, ecu_config_type_t type, ecu_index_type_t index, ecu_instance_t instance)
{
  error_t err = E_AGAIN;
  ecu_config_global_runtime_ctx_t *ctx = &ecu_config_global_runtime_ctx;

  do {
    BREAK_IF_ACTION(op >= ECU_CONFIG_OP_MAX || op <= ECU_CONFIG_OP_NONE, err = E_PARAM);
    BREAK_IF_ACTION(type >= ECU_CONFIG_TYPE_MAX, err = E_PARAM);
    BREAK_IF_ACTION(ctx->global_ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->process_type != ECU_CONFIG_PROCESS_TYPE_NONE, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE && ctx->op_request != op, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->op_request != ECU_CONFIG_OP_NONE && (ctx->op_req_type != type || ctx->op_req_index != index || ctx->op_req_instance != instance), err = E_INVALACT);

    if(ctx->op_request == ECU_CONFIG_OP_NONE) {
      ctx->op_req_type = type;
      ctx->op_req_index = index;
      ctx->op_req_instance = instance;
      ctx->op_request = op;
      ctx->op_req_errcode = E_AGAIN;
    } else {
      if(ctx->op_req_errcode != E_AGAIN) {
        err = ctx->op_req_errcode;
        ctx->op_request = ECU_CONFIG_OP_NONE;
      }
    }
  } while(0);

  return err;
}
