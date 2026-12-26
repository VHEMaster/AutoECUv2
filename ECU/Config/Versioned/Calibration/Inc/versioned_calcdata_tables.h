/*
 * versioned_calcdata_tables.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_TABLES_H_
#define CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_TABLES_H_

#include "versioned_calcdata_ref.h"
#include "versioned_tables.h"

#include "versioned_calcdata_ids.h"

typedef struct {
    ecu_core_calcdata_parameter_ref_t parameter;
    ecu_config_tables_table_index_t table_index;
    ecu_config_calcdata_dependency_time_t time;
}ecu_config_calcdata_axis_t;

typedef struct {
    ecu_config_calcdata_output_data_type_t type;
    ecu_config_tables_table_index_t table_index;
    bool interpolation_limit;
    ecu_core_runtime_value_ctx_t failsafe;

    ecu_config_calcdata_axis_t axis_x;
    ecu_config_calcdata_axis_t axis_y;
}ecu_config_calcdata_table_t;

typedef struct {
    ecu_config_calcdata_table_t common[CALCDATA_TABLE_COMMON_MAX];
    ecu_config_calcdata_table_t banks[ECU_BANK_MAX][CALCDATA_TABLE_BANK_MAX];
    ecu_config_calcdata_table_t cylinders[ECU_CYLINDER_MAX][CALCDATA_TABLE_CYLINDER_MAX];
}ecu_config_calcdata_tables_t;

typedef struct {
    ecu_config_calcdata_table_type_t type;
    uint32_t instance;
    union {
        ecu_config_calcdata_table_common_t common;
        ecu_config_calcdata_table_bank_t bank;
        ecu_config_calcdata_table_cylinder_t cylinder;
    };
    ecu_config_tables_table_index_t table_index;
}ecu_config_calcdata_multimap_override_t;

#endif /* CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_TABLES_H_ */
