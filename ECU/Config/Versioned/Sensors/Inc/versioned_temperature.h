/*
 * versioned_temperature.h
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TEMPERATURE_H_
#define CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TEMPERATURE_H_

#include "common.h"
#include "time.h"
#include "config_gpio.h"

typedef enum {
  TEMPERATURE_CONFIG_VERSION_V1 = 0,
  TEMPERATURE_CONFIG_VERSION_MAX
}temperature_config_versions_t;

#define TEMPERATURE_RELATION_ITEMS_MAX    64
#define TEMPERATURE_RELATION_ITEMS_MIN    8

typedef enum {
  TEMPERATURE_SIGNAL_MODE_VOLTAGE = 0,
  TEMPERATURE_SIGNAL_MODE_RESISTANCE,
  TEMPERATURE_SIGNAL_MODE_MAX
}temperature_config_signal_mode_t;

typedef enum {
  TEMPERATURE_CALC_MODE_TABLE_REF_VALUE = 0,
  TEMPERATURE_CALC_MODE_TABLE_VALUE,
  TEMPERATURE_CALC_MODE_RESISTANCE_CALCULATED,
  TEMPERATURE_CALC_MODE_MAX
}temperature_config_calc_mode_t;

typedef struct {
    uint32_t items;
    float input[TEMPERATURE_RELATION_ITEMS_MAX];
    float output[TEMPERATURE_RELATION_ITEMS_MAX];
}temperature_config_relation_t;

typedef struct {
    temperature_config_relation_t table;
    float input_low;
    float input_high;
    float input_step;
}temperature_config_signal_mode_cfg_t;

typedef struct {
    float calibration_resistance;
    float calibration_temperature;
    float thermistor_beta;
}temperature_config_resistance_calc_cfg_t;

typedef struct {
    bool enabled;
    temperature_config_signal_mode_t signal_mode;
    temperature_config_calc_mode_t calc_mode;
    temperature_config_signal_mode_cfg_t signal_voltage_to_value;
    temperature_config_signal_mode_cfg_t signal_resistance_to_value;
    temperature_config_resistance_calc_cfg_t signal_resistance_calculated;
    float slew_rate;

    time_delta_us_t boot_time;

    ecu_gpio_input_pin_t input_pin;

    uint32_t align ALIGNED_CACHE;
}temperature_config_v1_t ALIGNED_CACHE;

typedef temperature_config_v1_t temperature_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TEMPERATURE_H_ */
