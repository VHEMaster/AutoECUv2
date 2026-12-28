/*
 * calibration_memory_private.h
 *
 *  Created on: Dec 26, 2026
 */

#ifndef CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_PRIVATE_H_
#define CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_PRIVATE_H_

#include "calibration_memory.h"

error_t ecu_calibration_memory_rpc(ecu_calibration_memory_address_t address, uint32_t offset, void *response,
    const void *argument, uint32_t bytes);

#ifdef CORE_CM7
error_t ecu_calibration_memory_access(ecu_calibration_memory_address_t address, uint32_t offset, void *response,
    const void *argument, uint32_t bytes);
#include "config_engine.h"

typedef struct {
    ecu_calibration_memory_header_t header;
    const ecu_config_calcdata_table_t *config;
    const float *axis_x;
    const float *axis_y;
    const float *values;
}ecu_calibration_memory_view_t;

void ecu_adaptation_axis_changed(const float *axis);
uint32_t ecu_adaptation_base_revision(ecu_config_calcdata_table_common_t id);
error_t ecu_calibration_parameter_burn(ecu_calibration_parameter_t parameter);
error_t ecu_adaptation_access(ecu_calibration_memory_address_t address, uint32_t offset,
    void *response, const void *argument, uint32_t bytes);
error_t ecu_calibration_memory_resolve(ecu_calibration_memory_address_t address,
    const ecu_config_engine_calibration_t *calibration, ecu_calibration_memory_view_t *view);
error_t ecu_calibration_memory_table_read(const ecu_calibration_memory_view_t *view,
    uint32_t offset, void *data, uint32_t bytes);
error_t ecu_calibration_memory_table_write(const ecu_calibration_memory_view_t *view,
    const ecu_config_tables_t *tables, uint32_t offset, const void *data, uint32_t bytes);
error_t ecu_calibration_memory_parameter_access(ecu_calibration_parameter_t parameter,
    uint32_t offset, void *response, const void *argument, uint32_t bytes);
#endif /* CORE_CM7 */

#endif /* CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_PRIVATE_H_ */
