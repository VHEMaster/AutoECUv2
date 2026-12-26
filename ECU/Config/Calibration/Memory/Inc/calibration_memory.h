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

error_t ecu_calibration_memory_get_size(ecu_calibration_memory_address_t address, uint32_t *size);
error_t ecu_calibration_memory_get_header(ecu_calibration_memory_address_t address,
    ecu_calibration_memory_header_t *header);
error_t ecu_calibration_memory_get_indices(ecu_calibration_memory_address_t address,
    ecu_calibration_memory_indices_t *indices);
error_t ecu_calibration_memory_read(ecu_calibration_memory_address_t address,
    uint32_t offset, void *data, uint32_t bytes);
error_t ecu_calibration_memory_write(ecu_calibration_memory_address_t address,
    uint32_t offset, const void *data, uint32_t bytes);

#ifdef CORE_CM7
typedef struct {
    uint32_t size;
    error_t (*read)(uint32_t offset, void *data, uint32_t bytes);
    error_t (*write)(uint32_t offset, const void *data, uint32_t bytes);
}ecu_calibration_parameter_page_t;

error_t ecu_calibration_memory_register_page(ecu_calibration_parameter_t parameter,
    const ecu_calibration_parameter_page_t *page);
#endif /* CORE_CM7 */

#endif /* CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_H_ */
