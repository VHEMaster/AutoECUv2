/*
 * versioned_calcdata_ref.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_REF_H_
#define CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_REF_H_

#include "config_common_types.h"
#include "versioned_io.h"

typedef enum {
  CALCDATA_ADDRESS_DIRECT = 0,
  CALCDATA_ADDRESS_IO,
  CALCDATA_ADDRESS_GLOBAL,
  CALCDATA_ADDRESS_BANK,
  CALCDATA_ADDRESS_CYLINDER,
  CALCDATA_ADDRESS_MAX
}ecu_core_calcdata_address_t;

typedef enum {
  CALCDATA_INSTANCE_FIXED = 0,
  CALCDATA_INSTANCE_CURRENT_BANK,
  CALCDATA_INSTANCE_CURRENT_CYLINDER,
  CALCDATA_INSTANCE_MAX
}ecu_core_calcdata_instance_mode_t;

typedef struct {
    ecu_core_calcdata_io_role_t role;
    ecu_core_calcdata_instance_mode_t instance_mode;
    ecu_config_io_instance_t slot;
    ecu_bank_t instance;
    ecu_config_common_read_write_t read_write;
    ecu_config_common_entity_parameter_t parameter;
}ecu_core_calcdata_io_ref_t;

typedef struct {
    ecu_core_calcdata_instance_mode_t instance_mode;
    ecu_calcdata_bank_read_params_t parameter;
    ecu_bank_t instance;
}ecu_core_calcdata_bank_ref_t;

typedef struct {
    ecu_core_calcdata_instance_mode_t instance_mode;
    ecu_calcdata_cylinder_read_params_t parameter;
    ecu_cylinder_t instance;
}ecu_core_calcdata_cylinder_ref_t;

typedef struct {
    ecu_core_calcdata_address_t address;
    union {
        ecu_config_parameter_id_t direct;
        ecu_core_calcdata_io_ref_t io;
        ecu_calcdata_global_read_params_t global;
        ecu_core_calcdata_bank_ref_t bank;
        ecu_core_calcdata_cylinder_ref_t cylinder;
    };
}ecu_core_calcdata_parameter_ref_t;

typedef enum {
  CALCDATA_DEPENDENCY_CURRENT = 0,
  CALCDATA_DEPENDENCY_PREVIOUS,
  CALCDATA_DEPENDENCY_MAX
}ecu_config_calcdata_dependency_time_t;

typedef struct {
    ecu_core_calcdata_parameter_ref_t parameter;
    ecu_config_calcdata_dependency_time_t time;
}ecu_core_calcdata_dependency_t;

#endif /* CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_REF_H_ */
