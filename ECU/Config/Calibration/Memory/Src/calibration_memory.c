/*
 * calibration_memory.c
 *
 *  Created on: Dec 26, 2026
 */

#include "calibration_memory.h"

static const uint32_t counts[ECU_CALIBRATION_MEMORY_TYPE_MAX] = {
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_BANK] = CALCDATA_ADAPTATION_BANK_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_CYLINDER] = CALCDATA_ADAPTATION_CYLINDER_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_CONTROL] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_PARAMETER] = ECU_CALIBRATION_PARAMETER_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON] = CALCDATA_TABLE_COMMON_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK] = CALCDATA_TABLE_BANK_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER] = CALCDATA_TABLE_CYLINDER_MAX,
};

static const uint32_t instances_max[ECU_CALIBRATION_MEMORY_TYPE_MAX] = {
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_BANK] = ECU_BANK_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_CYLINDER] = ECU_CYLINDER_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_CONTROL] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_PARAMETER] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON] = 1u,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK] = ECU_BANK_MAX,
    [ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER] = ECU_CYLINDER_MAX,
};

error_t ecu_calibration_memory_get_count(ecu_calibration_memory_type_t type, uint32_t *count)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)type >= ECU_CALIBRATION_MEMORY_TYPE_MAX || count == NULL, err = E_PARAM);
    *count = counts[type];

  } while(0);

  return err;
}

error_t ecu_calibration_memory_get_instances(ecu_calibration_memory_type_t type, uint32_t *instances)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)type >= ECU_CALIBRATION_MEMORY_TYPE_MAX || instances == NULL, err = E_PARAM);
    *instances = instances_max[type];

  } while(0);

  return err;
}

error_t ecu_calibration_memory_address_validate(ecu_calibration_memory_address_t address)
{
  ecu_calibration_memory_type_t type = address.bitfield.type;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(type >= ECU_CALIBRATION_MEMORY_TYPE_MAX, err = E_PARAM);
    BREAK_IF_ACTION(address.bitfield.index >= counts[type], err = E_PARAM);
    BREAK_IF_ACTION(address.bitfield.instance >= instances_max[type], err = E_PARAM);
    BREAK_IF_ACTION(address.bitfield.multimap >= CALCDATA_MULTIMAP_MAX, err = E_PARAM);
    BREAK_IF_ACTION((type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER || type >= ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON) &&
        address.bitfield.multimap != CALCDATA_MULTIMAP_BASE, err = E_PARAM);

  } while(0);

  return err;
}
