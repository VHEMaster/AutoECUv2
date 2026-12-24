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

STATIC_ASSERT(ECU_CONFIG_PARAMETERS_MAX <= ITEMSOF(((ecu_config_calcdata_source_policies_t *)0)->parameters),
    "CalcData source policy capacity");

error_t ecu_calibration_calcdata_source_policies_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_source_policies_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    BREAK_IF_ACTION(config == NULL, err = E_PARAM);
    memset(config->parameters, CALCDATA_SOURCE_EXTERNAL_PREFERRED, sizeof(config->parameters));

  } while(0);

  return err;
}
