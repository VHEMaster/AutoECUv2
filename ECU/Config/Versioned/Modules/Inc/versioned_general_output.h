/*
 * versioned_general_output.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_OUTPUT_H_
#define CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_OUTPUT_H_

#include "common.h"
#include "config_gpio.h"
#include "time.h"

#define GENERAL_OUTPUT_CHANNELS_MAX (32u)

typedef enum {
  GENERAL_OUTPUT_CONFIG_VERSION_V1 = 0,
  GENERAL_OUTPUT_CONFIG_VERSION_MAX
}general_output_config_versions_t;

typedef struct {
    float threshold_on;
    float threshold_off;
    bool inverted;
}general_output_calcdata_config_t;

typedef struct {
    bool enabled;
    ecu_gpio_output_pin_t output_pin;
    bool inverted;
    bool failsafe_value;
    time_delta_us_t delay_on;
    time_delta_us_t delay_off;

    general_output_calcdata_config_t calcdata;
}general_output_channel_config_t;

typedef struct {
    bool enabled;
    general_output_channel_config_t channels[GENERAL_OUTPUT_CHANNELS_MAX];

    uint32_t align ALIGNED_CACHE;
}general_output_config_v1_t ALIGNED_CACHE;

typedef general_output_config_v1_t general_output_config_t;

#endif /* CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_OUTPUT_H_ */
