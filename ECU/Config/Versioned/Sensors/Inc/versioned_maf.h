/*
 * versioned_maf.h
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_SENSORS_INC_VERSIONED_MAF_H_
#define CONFIG_VERSIONED_SENSORS_INC_VERSIONED_MAF_H_

#include "common.h"
#include "time.h"
#include "config_gpio.h"

typedef enum {
  MAF_CONFIG_VERSION_V1 = 0,
  MAF_CONFIG_VERSION_MAX
}maf_config_versions_t;

#define MAF_RELATION_ITEMS_MAX    256
#define MAF_RELATION_ITEMS_MIN    8

typedef enum {
  MAF_CALC_MODE_VOLTAGE_STEP_TABLE = 0,
  MAF_CALC_MODE_VOLTAGE_REF_TABLE,
  MAF_CALC_MODE_FREQUENCY_REF_TABLE,
  MAF_CALC_MODE_VOLTAGE_OFFSET_GAIN,
  MAF_CALC_MODE_FREQUENCY_OFFSET_GAIN,
  MAF_CALC_MODE_MAX
}maf_config_calc_mode_t;

typedef struct {
    uint32_t items;
    float output[MAF_RELATION_ITEMS_MAX];
    float input_step;
    float input_low;
    float input_high;
}maf_config_step_t;

typedef struct {
    uint32_t items;
    float input[MAF_RELATION_ITEMS_MAX];
    float output[MAF_RELATION_ITEMS_MAX];
    float input_low;
    float input_high;
}maf_config_ref_t;

typedef struct {
    float gain;
    float offset;
    float input_low;
    float input_high;
}maf_config_gain_t;

typedef struct {
    bool enabled;
    maf_config_calc_mode_t calc_mode;
    maf_config_step_t signal_step_voltage_to_value;
    maf_config_ref_t signal_voltage_to_value;
    maf_config_ref_t signal_frequency_to_value;
    maf_config_gain_t signal_voltage_offset_gain;
    maf_config_gain_t signal_frequency_voltage_gain;

    time_delta_us_t boot_time;

    ecu_gpio_input_pin_t input_pin;

    uint32_t align ALIGNED_CACHE;
}maf_config_v1_t ALIGNED_CACHE;

typedef maf_config_v1_t maf_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_MAF_H_ */
