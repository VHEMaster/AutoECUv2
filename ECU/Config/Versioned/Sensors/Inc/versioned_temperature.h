/*
 * versioned_temperature.h
 *
 *  Created on: Nov 29, 2026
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

#define TEMPERATURE_RELATION_ITEMS_MAX    32
#define TEMPERATURE_RELATION_ITEMS_MIN    8

typedef enum {
  TEMPERATURE_CALC_MODE_VOLTAGE_STEP_TABLE = 0,
  TEMPERATURE_CALC_MODE_VOLTAGE_REF_TABLE,
  TEMPERATURE_CALC_MODE_RESISTANCE_REF_TABLE,
  TEMPERATURE_CALC_MODE_RESISTANCE_CALCULATED,
  TEMPERATURE_CALC_MODE_MAX
}temperature_config_calc_mode_t;

typedef struct {
    uint32_t items;
    float output[TEMPERATURE_RELATION_ITEMS_MAX];
    float input_step;
    float input_low;
    float input_high;
}temperature_config_step_t;

typedef struct {
    uint32_t items;
    float input[TEMPERATURE_RELATION_ITEMS_MAX];
    float output[TEMPERATURE_RELATION_ITEMS_MAX];
    float input_low;
    float input_high;
}temperature_config_ref_t;

typedef struct {
    float calibration_resistance;
    float calibration_temperature;
    float thermistor_beta;
    float input_low;
    float input_high;
}temperature_config_resistance_calc_t;

typedef struct {
    bool enabled;
    temperature_config_calc_mode_t calc_mode;
    temperature_config_step_t signal_step_voltage_to_value;
    temperature_config_ref_t signal_voltage_to_value;
    temperature_config_ref_t signal_resistance_to_value;
    temperature_config_resistance_calc_t signal_resistance_calculated;
    float slew_rate;

    time_delta_us_t boot_time;

    ecu_gpio_input_pin_t input_pin;

    uint32_t align ALIGNED_CACHE;
}temperature_config_v1_t ALIGNED_CACHE;

typedef temperature_config_v1_t temperature_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TEMPERATURE_H_ */
