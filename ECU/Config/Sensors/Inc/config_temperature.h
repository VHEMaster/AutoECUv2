/*
 * config_temperature.h
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_TEMPERATURE_H_
#define CONFIG_INC_CONFIG_TEMPERATURE_H_

#include "config_sensors_types.h"
#include "temperature.h"

typedef enum {
  ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE = 0,
  ECU_SENSOR_TEMPERATURE_READ_PARAM_INPUT_VALUE,
  ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED,
  ECU_SENSOR_TEMPERATURE_READ_PARAM_MAX,
}ecu_sensor_temperature_read_params_t;

error_t ecu_sensors_temperature_init(ecu_sensor_temperature_t instance, temperature_ctx_t *ctx);
error_t ecu_sensors_temperature_get_default_config(ecu_sensor_temperature_t instance, temperature_config_t *config);
error_t ecu_sensors_temperature_configure(ecu_sensor_temperature_t instance, const temperature_config_t *config);
error_t ecu_sensors_temperature_reset(ecu_sensor_temperature_t instance);

error_t ecu_sensors_temperature_get_value(ecu_sensor_temperature_t instance, temperature_data_t *data);
error_t ecu_sensors_temperature_get_diag(ecu_sensor_temperature_t instance, temperature_diag_t *diag);

#endif /* CONFIG_INC_CONFIG_TEMPERATURE_H_ */
