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

#include "config_global.h"
#include "config_calcdata.h"
#include "flash_memory_layout.h"
#include "config_calcdata_setup.h"
#include "config_calcdata_source_policies.h"

#define CALCDATA_PARAMETER_ID_SIZE  4
#define CALCDATA_PARAMETER_REF_SIZE 20
#define CALCDATA_TABLE_SIZE         64

STATIC_ASSERT(sizeof(ecu_config_calcdata_t) + ECU_FLASH_SECTION_HEADER_LENGTH <= ECU_FLASH_CALCDATA_SIZE, "CalcData flash capacity");
STATIC_ASSERT(sizeof(ecu_config_parameter_id_t) == CALCDATA_PARAMETER_ID_SIZE, "Parameter ID layout");
STATIC_ASSERT(sizeof(ecu_core_calcdata_parameter_ref_t) == CALCDATA_PARAMETER_REF_SIZE, "Parameter reference layout");
STATIC_ASSERT(sizeof(ecu_config_calcdata_table_t) == CALCDATA_TABLE_SIZE, "Table layout");

error_t ecu_calibration_calcdata_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = ecu_calibration_calcdata_tables_get_default_config(&config->tables);
    BREAK_IF(err != E_OK);

    config->multimaps_count = 0;
    memset(config->multimaps, 0, sizeof(config->multimaps));
    err = ecu_calibration_calcdata_setup_get_default_config(instance, &config->setup);
    BREAK_IF(err != E_OK);

    err = ecu_calibration_calcdata_source_policies_get_default_config(instance, &config->source_policies);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
