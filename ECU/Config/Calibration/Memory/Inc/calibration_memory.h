/*
 * calibration_memory.h
 *
 *  Created on: Dec 26, 2026
 */

#ifndef CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_H_
#define CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_H_

#include "calibration_memory_types.h"

error_t ecu_calibration_memory_get_count(ecu_calibration_memory_type_t type, uint32_t *count);
error_t ecu_calibration_memory_get_instances(ecu_calibration_memory_type_t type, uint32_t *instances);
error_t ecu_calibration_memory_address_validate(ecu_calibration_memory_address_t address);

#endif /* CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_H_ */
