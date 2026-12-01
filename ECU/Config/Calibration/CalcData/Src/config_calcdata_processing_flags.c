/*
 * config_calcdata_processing_flags.c
 *
 *  Created on: Dec 1, 2026
 *      Author: VHEMaster
 */

#include "common.h"
#include "config_calibration.h"
#include "versioned_calibration.h"

#include "config_global.h"

static const ecu_config_calcdata_processing_flags_t cfg_setup = {
    .disable_engine = false,

    .disable_air = false,
    .disable_idle = false,
    .disable_ignition = false,
    .disable_injection = false,
    .disable_etc = false,
    .disable_stepper = false,
    .disable_knockwindow = false,
    .disable_startup = false,
};

error_t ecu_calibration_calcdata_processing_flags_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_processing_flags_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    memcpy(config, &cfg_setup, sizeof(cfg_setup));

  } while(0);

  return err;
}
