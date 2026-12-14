/*
 * config_io.c
 *
 *  Created on: Jun 9, 2024
 *      Author: VHEMaster
 */

#include "common.h"
#include "config_calibration.h"
#include "versioned_calibration.h"

static const ecu_config_io_t ecu_calibration_io_config_default = {
    .banked = {
      .global = {
          .sensor_ckp = {
              [ECU_CONFIG_IO_CKP_PRIMARY] = ECU_SENSOR_CKP_1,
          },
          .sensor_vss = {
              [ECU_CONFIG_IO_VSS_PRIMARY] = ECU_SENSOR_VSS_1,
          },
          .sensor_aps = {
              [ECU_CONFIG_IO_APS_ACCELERATOR] = ECU_SENSOR_APS_1,
          },
          .sensor_ect = {
              [ECU_CONFIG_IO_ECT_PRIMARY] = ECU_SENSOR_TEMPERATURE_1,
              [ECU_CONFIG_IO_ECT_SECONDARY] = ECU_SENSOR_NONE,
          },
          .sensor_ots = {
              [ECU_CONFIG_IO_OTS_PRIMARY] = ECU_SENSOR_NONE,
          },
          .sensor_ops = {
              [ECU_CONFIG_IO_OPS_PRIMARY] = ECU_SENSOR_NONE,
          },
          .sensor_bps = {
              [ECU_CONFIG_IO_BPS_PRIMARY] = ECU_SENSOR_NONE,
          },

          .module_fuelpump = {
              [ECU_CONFIG_IO_FUELPUMP_PRIMARY] = ECU_MODULE_FUELPUMP_1,
          },
          .module_coolingfan = {
              [ECU_CONFIG_IO_COOLINGFAN_PRIMARY] = ECU_MODULE_COOLINGFAN_1,
              [ECU_CONFIG_IO_COOLINGFAN_SECONDARY] = ECU_MODULE_COOLINGFAN_2,
          },
          .module_ignpower = {
              [ECU_CONFIG_IO_IGNPOWER_PRIMARY] = ECU_MODULE_IGNPOWER_1,
          },
          .module_indication = {
              [ECU_CONFIG_IO_INDICATION_CHECKENGINE] = ECU_MODULE_INDICATION_1,
              [ECU_CONFIG_IO_INDICATION_SHIFT_GREEN] = ECU_MODULE_NONE,
              [ECU_CONFIG_IO_INDICATION_SHIFT_RED] = ECU_MODULE_NONE,
              [ECU_CONFIG_IO_INDICATION_CUTOFF] = ECU_MODULE_NONE,
              [ECU_CONFIG_IO_INDICATION_RSVD1] = ECU_MODULE_NONE,
              [ECU_CONFIG_IO_INDICATION_RSVD2] = ECU_MODULE_NONE,
          },
          .common = {
              .sensor_cmp = {
                  [ECU_CONFIG_IO_CMP_SOHC] = ECU_SENSOR_CMP_1,
                  [ECU_CONFIG_IO_CMP_DOHC_INTAKE] = ECU_SENSOR_NONE,
                  [ECU_CONFIG_IO_CMP_DOHC_EXHAUST] = ECU_SENSOR_NONE,
              },
              .sensor_egt = {
                  [ECU_CONFIG_IO_EGT_PRIMARY] = ECU_SENSOR_NONE,
              },
              .sensor_iat = {
                  [ECU_CONFIG_IO_IAT_MANIFOLD] = ECU_SENSOR_TEMPERATURE_3,
                  [ECU_CONFIG_IO_IAT_THROTTLE] = ECU_SENSOR_NONE,
                  [ECU_CONFIG_IO_IAT_INLET] = ECU_SENSOR_TEMPERATURE_4,
              },
              .sensor_maf = {
                  [ECU_CONFIG_IO_MAF_PRIMARY] = ECU_SENSOR_MAF_1,
              },
              .sensor_map = {
                  [ECU_CONFIG_IO_MAP_MANIFOLD] = ECU_SENSOR_PRESSURE_1,
                  [ECU_CONFIG_IO_MAP_THROTTLE] = ECU_SENSOR_NONE,
              },
              .sensor_tps = {
                  [ECU_CONFIG_IO_TPS_PRIMARY] = ECU_SENSOR_TPS_1,
              },
              .sensor_fps = {
                  [ECU_CONFIG_IO_FPS_PRIMARY] = ECU_SENSOR_NONE,
              },
              .sensor_fts = {
                  [ECU_CONFIG_IO_FTS_PRIMARY] = ECU_SENSOR_NONE,
              },

              .device_stepper = {
                  [ECU_CONFIG_IO_STEPPER_IDLEVALVE] = ECU_DEVICE_NONE,
              },
              .device_wbo2 = {
                  [ECU_CONFIG_IO_WBO2_PRIMARY] = ECU_DEVICE_WBO2_1,
              },

              .module_etc = {
                  [ECU_CONFIG_IO_ETC_PRIMARY] = ECU_MODULE_ETC_1,
              },
              .module_vvt = {
                  [ECU_CONFIG_IO_VVT_SOHC] = ECU_MODULE_NONE,
                  [ECU_CONFIG_IO_VVT_DOHC_INTAKE] = ECU_MODULE_NONE,
                  [ECU_CONFIG_IO_VVT_DOHC_EXHAUST] = ECU_MODULE_NONE,
              },
              .module_wgcv = {
                  [ECU_CONFIG_IO_WGCV_PRIMARY] = ECU_MODULE_NONE,
              },
          },
      },

      .banks = {
          [ECU_BANK_1] = {
              .common = {
                  .sensor_cmp = {
                      [ECU_CONFIG_IO_CMP_SOHC] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_CMP_DOHC_INTAKE] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_CMP_DOHC_EXHAUST] = ECU_SENSOR_NONE,
                  },
                  .sensor_egt = {
                      [ECU_CONFIG_IO_EGT_PRIMARY] = ECU_SENSOR_EGT_1,
                  },
                  .sensor_iat = {
                      [ECU_CONFIG_IO_IAT_MANIFOLD] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_IAT_THROTTLE] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_IAT_INLET] = ECU_SENSOR_NONE,
                  },
                  .sensor_maf = {
                      [ECU_CONFIG_IO_MAF_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_map = {
                      [ECU_CONFIG_IO_MAP_MANIFOLD] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_MAP_THROTTLE] = ECU_SENSOR_NONE,
                  },
                  .sensor_tps = {
                      [ECU_CONFIG_IO_TPS_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_fps = {
                      [ECU_CONFIG_IO_FPS_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_fts = {
                      [ECU_CONFIG_IO_FTS_PRIMARY] = ECU_SENSOR_NONE,
                  },

                  .device_stepper = {
                      [ECU_CONFIG_IO_STEPPER_IDLEVALVE] = ECU_DEVICE_NONE,
                  },
                  .device_wbo2 = {
                      [ECU_CONFIG_IO_WBO2_PRIMARY] = ECU_DEVICE_NONE,
                  },

                  .module_etc = {
                      [ECU_CONFIG_IO_ETC_PRIMARY] = ECU_MODULE_NONE,
                  },
                  .module_vvt = {
                      [ECU_CONFIG_IO_VVT_SOHC] = ECU_MODULE_NONE,
                      [ECU_CONFIG_IO_VVT_DOHC_INTAKE] = ECU_MODULE_NONE,
                      [ECU_CONFIG_IO_VVT_DOHC_EXHAUST] = ECU_MODULE_NONE,
                  },
                  .module_wgcv = {
                      [ECU_CONFIG_IO_WGCV_PRIMARY] = ECU_MODULE_NONE,
                  },
              },
          },
          [ECU_BANK_2] = {
              .common = {
                  .sensor_cmp = {
                      [ECU_CONFIG_IO_CMP_SOHC] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_CMP_DOHC_INTAKE] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_CMP_DOHC_EXHAUST] = ECU_SENSOR_NONE,
                  },
                  .sensor_egt = {
                      [ECU_CONFIG_IO_EGT_PRIMARY] = ECU_SENSOR_EGT_2,
                  },
                  .sensor_iat = {
                      [ECU_CONFIG_IO_IAT_MANIFOLD] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_IAT_THROTTLE] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_IAT_INLET] = ECU_SENSOR_NONE,
                  },
                  .sensor_maf = {
                      [ECU_CONFIG_IO_MAF_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_map = {
                      [ECU_CONFIG_IO_MAP_MANIFOLD] = ECU_SENSOR_NONE,
                      [ECU_CONFIG_IO_MAP_THROTTLE] = ECU_SENSOR_NONE,
                  },
                  .sensor_tps = {
                      [ECU_CONFIG_IO_TPS_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_fps = {
                      [ECU_CONFIG_IO_FPS_PRIMARY] = ECU_SENSOR_NONE,
                  },
                  .sensor_fts = {
                      [ECU_CONFIG_IO_FTS_PRIMARY] = ECU_SENSOR_NONE,
                  },

                  .device_stepper = {
                      [ECU_CONFIG_IO_STEPPER_IDLEVALVE] = ECU_DEVICE_NONE,
                  },
                  .device_wbo2 = {
                      [ECU_CONFIG_IO_WBO2_PRIMARY] = ECU_DEVICE_NONE,
                  },

                  .module_etc = {
                      [ECU_CONFIG_IO_ETC_PRIMARY] = ECU_MODULE_NONE,
                  },
                  .module_vvt = {
                      [ECU_CONFIG_IO_VVT_SOHC] = ECU_MODULE_NONE,
                      [ECU_CONFIG_IO_VVT_DOHC_INTAKE] = ECU_MODULE_NONE,
                      [ECU_CONFIG_IO_VVT_DOHC_EXHAUST] = ECU_MODULE_NONE,
                  },
                  .module_wgcv = {
                      [ECU_CONFIG_IO_WGCV_PRIMARY] = ECU_MODULE_NONE,
                  },
              },
          },
      },
    }
};

error_t ecu_calibration_io_get_default_config(ecu_calibration_instance_t instance, ecu_config_io_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    memcpy(config, &ecu_calibration_io_config_default, sizeof(ecu_config_io_t));

  } while(0);

  return err;
}
