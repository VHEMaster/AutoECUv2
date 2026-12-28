/*
 * versioned_pressure.h
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_SENSORS_INC_VERSIONED_PRESSURE_H_
#define CONFIG_VERSIONED_SENSORS_INC_VERSIONED_PRESSURE_H_

#include "common.h"
#include "time.h"
#include "config_gpio.h"

typedef enum {
  PRESSURE_CONFIG_VERSION_V1 = 0,
  PRESSURE_CONFIG_VERSION_MAX
}pressure_config_versions_t;

#define PRESSURE_RELATION_ITEMS_MAX    32
#define PRESSURE_RELATION_ITEMS_MIN    4

typedef enum {
  PRESSURE_CALC_MODE_VOLTAGE_STEP_TABLE = 0,
  PRESSURE_CALC_MODE_VOLTAGE_REF_TABLE,
  PRESSURE_CALC_MODE_FREQUENCY_REF_TABLE,
  PRESSURE_CALC_MODE_VOLTAGE_OFFSET_GAIN,
  PRESSURE_CALC_MODE_FREQUENCY_OFFSET_GAIN,
  PRESSURE_CALC_MODE_RESISTANCE_REF_TABLE,
  PRESSURE_CALC_MODE_MAX
}pressure_config_calc_mode_t;

typedef struct {
    uint32_t items;
    float output[PRESSURE_RELATION_ITEMS_MAX];
    float input_step;
    float input_low;
    float input_high;
}pressure_config_step_t;

typedef struct {
    uint32_t items;
    float input[PRESSURE_RELATION_ITEMS_MAX];
    float output[PRESSURE_RELATION_ITEMS_MAX];
    float input_low;
    float input_high;
}pressure_config_ref_t;

typedef struct {
    float gain;
    float offset;
    float input_low;
    float input_high;
}pressure_config_gain_t;

typedef struct {
    bool enabled;
    pressure_config_calc_mode_t calc_mode;
    pressure_config_step_t signal_step_voltage_to_value;
    pressure_config_ref_t signal_voltage_to_value;
    pressure_config_ref_t signal_frequency_to_value;
    pressure_config_gain_t signal_voltage_offset_gain;
    pressure_config_gain_t signal_frequency_voltage_gain;
    pressure_config_ref_t signal_resistance_to_value;
    float slew_rate;

    time_delta_us_t boot_time;

    ecu_gpio_input_pin_t input_pin;

    uint32_t align ALIGNED_CACHE;
}pressure_config_v1_t ALIGNED_CACHE;

typedef pressure_config_v1_t pressure_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_PRESSURE_H_ */
