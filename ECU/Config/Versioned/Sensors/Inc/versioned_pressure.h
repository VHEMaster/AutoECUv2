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

#define PRESSURE_RELATION_ITEMS_MAX    64
#define PRESSURE_RELATION_ITEMS_MIN    4

typedef enum {
  PRESSURE_SIGNAL_MODE_VOLTAGE = 0,
  PRESSURE_SIGNAL_MODE_FREQUENCY,
  PRESSURE_SIGNAL_MODE_RESISTANCE,
  PRESSURE_SIGNAL_MODE_MAX
}pressure_config_signal_mode_t;

typedef enum {
  PRESSURE_CALC_MODE_TABLE_REF_VALUE = 0,
  PRESSURE_CALC_MODE_TABLE_VALUE,
  PRESSURE_CALC_MODE_OFFSET_GAIN,
  PRESSURE_CALC_MODE_MAX
}pressure_config_calc_mode_t;

typedef struct {
    uint32_t items;
    float input[PRESSURE_RELATION_ITEMS_MAX];
    float output[PRESSURE_RELATION_ITEMS_MAX];
}pressure_config_relation_t;

typedef struct {
    pressure_config_relation_t table;
    float input_low;
    float input_high;
    float input_step;
    float gain;
    float offset;
}pressure_config_signal_mode_cfg_t;

typedef struct {
    bool enabled;
    pressure_config_signal_mode_t signal_mode;
    pressure_config_calc_mode_t calc_mode;
    pressure_config_signal_mode_cfg_t signal_to_value[PRESSURE_SIGNAL_MODE_MAX];
    float slew_rate;

    time_delta_us_t boot_time;

    ecu_gpio_input_pin_t input_pin;

    uint32_t align ALIGNED_CACHE;
}pressure_config_v1_t ALIGNED_CACHE;

typedef pressure_config_v1_t pressure_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_PRESSURE_H_ */
