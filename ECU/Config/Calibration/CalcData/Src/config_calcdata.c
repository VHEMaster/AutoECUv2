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

static void adaptation_defaults(ecu_config_adaptations_t *config)
{
  static const float idle_rpm[] = { 500, 650, 800, 950, 1100, 1300, 1600, 2000 };
  static const float idle_maf[] = { 0, 5, 10, 15, 20, 30, 45, 60 };
  static const float rpm[] = { 600, 870, 1120, 1380, 1700, 2050, 2540, 3100, 3710, 4350, 4990, 5630, 6260, 6900, 7540, 8500 };
  static const float charge[] = { 33, 66, 99, 135, 168, 201, 237, 270, 303, 339, 372, 405, 441, 474, 507, 558 };
  static const ecu_config_calcdata_table_common_t targets[CALCDATA_ADAPTATION_BANK_MAX] = {
      [CALCDATA_ADAPTATION_VE_MAP] = CALCDATA_TABLE_VE_MAP,
      [CALCDATA_ADAPTATION_VE_TPS] = CALCDATA_TABLE_VE_TPS,
      [CALCDATA_ADAPTATION_IDLE_ETC] = CALCDATA_TABLE_ETC_IDLE_TARGET_POS,
      [CALCDATA_ADAPTATION_IDLE_STEPPER] = CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS,
      [CALCDATA_ADAPTATION_IDLE_ADVANCE] = CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE,
  };
  static const ecu_config_calibration_table_index_t slots[CALCDATA_ADAPTATION_BANK_MAX] = {
      [CALCDATA_ADAPTATION_VE_MAP] = ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_0,
      [CALCDATA_ADAPTATION_VE_TPS] = ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_2,
      [CALCDATA_ADAPTATION_IDLE_ETC] = ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_0,
      [CALCDATA_ADAPTATION_IDLE_STEPPER] = ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_2,
      [CALCDATA_ADAPTATION_IDLE_ADVANCE] = ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_4,
  };
  ecu_config_adaptation_t *item;

  memset(config, 0, sizeof(*config));
  config->common.calibration_table_index = ECU_CONFIG_CALIBRATION_TABLE_NONE;
  for(uint32_t group = 0; group < CALCDATA_ADAPTATION_BANK_MAX; group++) {
    for(uint32_t bank = 0; bank < ECU_BANK_MAX; bank++) {
      item = &config->bank[group][bank];
      item->base = targets[group];
      item->calibration_table_index = slots[group] + bank;
      item->cell_window = 0.5f;
      item->confirmed_threshold = 0.05f;
      item->inherit_axes = group == CALCDATA_ADAPTATION_VE_MAP || group == CALCDATA_ADAPTATION_VE_TPS;
      item->type = item->inherit_axes ? CALCDATA_CALIBRATION_TYPE_MULTIPLICATIVE : CALCDATA_CALIBRATION_TYPE_ADDITIVE;
      if(!item->inherit_axes) {
        memcpy(item->axis_x, idle_rpm, sizeof(idle_rpm));
        memcpy(item->axis_y, idle_maf, sizeof(idle_maf));
      }
    }
  }
  for(uint32_t group = 0; group < CALCDATA_ADAPTATION_CYLINDER_MAX; group++) {
    for(uint32_t cylinder = 0; cylinder < ECU_CYLINDER_MAX; cylinder++) {
      item = &config->cylinder[group][cylinder];
      item->base = CALCDATA_TABLE_IGNITION_ADVANCE;
      item->cell_window = 0.5f;
      item->confirmed_threshold = 0.05f;
      if(group == CALCDATA_ADAPTATION_KNOCK_RETARD) {
        item->calibration_table_index = ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_0 + cylinder;
        item->type = CALCDATA_CALIBRATION_TYPE_ADDITIVE;
      } else {
        item->calibration_table_index = ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_8 + cylinder;
        item->type = CALCDATA_CALIBRATION_TYPE_NONE;
      }
      memcpy(item->axis_x, rpm, sizeof(rpm));
      memcpy(item->axis_y, charge, sizeof(charge));
    }
  }
}

error_t ecu_calibration_calcdata_get_default_config(ecu_calibration_instance_t instance, ecu_config_calcdata_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = ecu_calibration_calcdata_tables_get_default_config(&config->tables);
    BREAK_IF(err != E_OK);

    adaptation_defaults(&config->adaptations);
    config->multimaps_count = 0;
    memset(config->multimaps, 0, sizeof(config->multimaps));
    err = ecu_calibration_calcdata_setup_get_default_config(instance, &config->setup);
    BREAK_IF(err != E_OK);

    err = ecu_calibration_calcdata_source_policies_get_default_config(instance, &config->source_policies);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
