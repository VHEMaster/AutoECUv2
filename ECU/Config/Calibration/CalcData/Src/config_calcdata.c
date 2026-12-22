/*
 * config_calcdata.c
 *
 *  Created on: Feb 11, 2025
 *      Author: VHEMaster
 */

#include <string.h>
#include "common.h"
#include "config_calibration.h"
#include "versioned_calibration.h"

#include "config_calcdata.h"
#include "config_calcdata_setup.h"
#include "config_calcdata_source_policies.h"
#include "config_calcdata_processing_flags.h"

error_t ecu_calibration_calcdata_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    config->maps_count = 0;
    memset(config->maps, 0, sizeof(config->maps));
    memcpy(config->tables, ecu_calcdata_default_tables, sizeof(config->tables));
    ecu_calibration_calcdata_setup_get_default_config(instance, &config->setup);
    ecu_calibration_calcdata_source_policies_get_default_config(instance, &config->source_policies);
    ecu_calibration_calcdata_processing_flags_get_default_config(instance, &config->processing_flags);

  } while(0);

  return err;
}
