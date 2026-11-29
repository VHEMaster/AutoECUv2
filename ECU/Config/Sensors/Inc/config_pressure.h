/*
 * config_pressure.h
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_PRESSURE_H_
#define CONFIG_INC_CONFIG_PRESSURE_H_

#include "config_sensors_types.h"
#include "pressure.h"

typedef enum {
  ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE = 0,
  ECU_SENSOR_PRESSURE_READ_PARAM_INPUT_VALUE,
  ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED,
  ECU_SENSOR_PRESSURE_READ_PARAM_MAX,
}ecu_sensor_pressure_read_params_t;

error_t ecu_sensors_pressure_init(ecu_sensor_pressure_t instance, pressure_ctx_t *ctx);
error_t ecu_sensors_pressure_get_default_config(ecu_sensor_pressure_t instance, pressure_config_t *config);
error_t ecu_sensors_pressure_configure(ecu_sensor_pressure_t instance, const pressure_config_t *config);
error_t ecu_sensors_pressure_reset(ecu_sensor_pressure_t instance);

error_t ecu_sensors_pressure_get_value(ecu_sensor_pressure_t instance, pressure_data_t *data);
error_t ecu_sensors_pressure_get_diag(ecu_sensor_pressure_t instance, pressure_diag_t *diag);

#endif /* CONFIG_INC_CONFIG_PRESSURE_H_ */
