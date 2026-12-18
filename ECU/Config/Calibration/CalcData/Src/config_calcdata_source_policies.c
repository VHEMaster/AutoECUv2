/*
 * config_calcdata_source_policies.c
 *
 *  Created on: Dec 1, 2026
 *      Author: VHEMaster
 */

#include "common.h"
#include "config_calibration.h"
#include "versioned_calibration.h"

#include "config_global.h"

static const ecu_config_calcdata_source_policies_t cfg_setup = {
    .instances = {
        [ECU_COMMON_ENTITY_DEVICE] = {
            [ECU_DEVICE_TYPE_PULSEDADC] = {

            },
            [ECU_DEVICE_TYPE_TCS] = {

            },
            [ECU_DEVICE_TYPE_FLEXIO] = {

            },
            [ECU_DEVICE_TYPE_WBO2] = {

            },
            [ECU_DEVICE_TYPE_STEPPER] = {

            },
            [ECU_DEVICE_TYPE_OUTPUT] = {

            },
            [ECU_DEVICE_TYPE_MOTOR] = {

            },
            [ECU_DEVICE_TYPE_FLASH] = {

            },
        },
        [ECU_COMMON_ENTITY_SENSOR] = {
            [ECU_SENSOR_TYPE_CKP] = {

            },
            [ECU_SENSOR_TYPE_CMP] = {

            },
            [ECU_SENSOR_TYPE_EGT] = {

            },
            [ECU_SENSOR_TYPE_MAF] = {

            },
            [ECU_SENSOR_TYPE_TPS] = {

            },
            [ECU_SENSOR_TYPE_VSS] = {

            },
            [ECU_SENSOR_TYPE_APS] = {

            },
            [ECU_SENSOR_TYPE_PRESSURE] = {

            },
            [ECU_SENSOR_TYPE_TEMPERATURE] = {

            },
        },
        [ECU_COMMON_ENTITY_MODULE] = {
            [ECU_MODULE_TYPE_ETC] = {

            },
            [ECU_MODULE_TYPE_VVT] = {

            },
            [ECU_MODULE_TYPE_GENERAL_INPUT] = {

            },
            [ECU_MODULE_TYPE_GENERAL_OUTPUT] = {

            },
            [ECU_MODULE_TYPE_FUELPUMP] = {

            },
            [ECU_MODULE_TYPE_COOLINGFAN] = {

            },
            [ECU_MODULE_TYPE_IGNPOWER] = {

            },
            [ECU_MODULE_TYPE_INDICATION] = {

            },
            [ECU_MODULE_TYPE_WGCV] = {

            },
        },
        [ECU_COMMON_ENTITY_TIMING] = {
            [ECU_TIMING_TYPE_BASE] = {

            },
            [ECU_TIMING_TYPE_IGNITION] = {

            },
            [ECU_TIMING_TYPE_INJECTION] = {

            },
            [ECU_TIMING_TYPE_CYBALANCE] = {

            },
            [ECU_TIMING_TYPE_KNOCKWINDOW] = {

            },
        },
        [ECU_COMMON_ENTITY_CALCDATA] = {
            [ECU_CALCDATA_TYPE_GLOBAL] = {

            },
            [ECU_CALCDATA_TYPE_BANK] = {

            },
            [ECU_CALCDATA_TYPE_CYLINDER] = {

            },
        },
    },
};

error_t ecu_calibration_calcdata_source_policies_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_source_policies_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    memcpy(config, &cfg_setup, sizeof(cfg_setup));

  } while(0);

  return err;
}
