/*
 * config_tps.h
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_TPS_H_
#define CONFIG_INC_CONFIG_TPS_H_

#include "config_sensors.h"
#include "tps.h"

typedef enum {
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION = 0,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION_UNFILTERED,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION_RAW_A,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION_RAW_B,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_VOLTAGE_A,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_VOLTAGE_B,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_GEOMETRIC_AREA_REL,
  ECU_SENSOR_TPS_READ_PARAM_THROTTLE_GEOMETRIC_AREA_ABS,
  ECU_SENSOR_TPS_READ_PARAM_TRUSTED,
  ECU_SENSOR_TPS_READ_PARAM_MAX,
}ecu_sensor_tps_read_params_t;

error_t ecu_sensors_tps_init(ecu_sensor_tps_t instance, tps_ctx_t *ctx);
error_t ecu_sensors_tps_get_default_config(ecu_sensor_tps_t instance, tps_config_t *config);
error_t ecu_sensors_tps_configure(ecu_sensor_tps_t instance, const tps_config_t *config);
error_t ecu_sensors_tps_reset(ecu_sensor_tps_t instance);

error_t ecu_sensors_tps_get_value(ecu_sensor_tps_t instance, tps_data_t *data);
error_t ecu_sensors_tps_get_diag(ecu_sensor_tps_t instance, tps_diag_t *diag);
error_t ecu_sensors_tps_get_position_from_area(ecu_sensor_tps_t instance, float geometric_area, float *p_position);
error_t ecu_sensors_tps_get_area_from_position(ecu_sensor_tps_t instance, float position, float *p_geometric_area);

#endif /* CONFIG_INC_CONFIG_TPS_H_ */
