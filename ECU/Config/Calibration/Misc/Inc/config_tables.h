/*
 * config_tables.h
 *
 *  Created on: Feb 11, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_TABLES_H_
#define CONFIG_INC_CONFIG_TABLES_H_

#include "versioned_calibration.h"

error_t ecu_calibration_tables_get_default_config(ecu_calibration_instance_t instance, ecu_config_tables_t *config);

error_t ecu_calibration_tables_get_data(const ecu_config_tables_t *tables, ecu_config_tables_table_index_t index,
    uint8_t *size, const float **data);
error_t ecu_calibration_tables_validate_axis(const float *points, uint8_t length);

#endif /* CONFIG_INC_CONFIG_TABLES_H_ */
