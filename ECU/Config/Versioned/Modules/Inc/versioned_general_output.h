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
#include "powermoding_types.h"

#define GENERAL_OUTPUT_CHANNELS_MAX (32u)
#define GENERAL_OUTPUT_FREQUENCY_MAX (1000.0f)

typedef enum {
  GENERAL_OUTPUT_MODE_DIGITAL = 0,
  GENERAL_OUTPUT_MODE_PWM,
  GENERAL_OUTPUT_MODE_FREQUENCY,
  GENERAL_OUTPUT_MODE_MAX
}general_output_mode_t;

typedef struct {
    float frequency; // Hz
    float gain;
    float offset;
}general_output_pwm_config_t;

typedef struct {
    float dutycycle; // 0..1
    float gain;
    float offset;
}general_output_frequency_config_t;

typedef enum {
  GENERAL_OUTPUT_CONFIG_VERSION_V1 = 0,
  GENERAL_OUTPUT_CONFIG_VERSION_MAX
}general_output_config_versions_t;

#define GENERAL_OUTPUT_TRANSITIONS_MAX (4u)

typedef enum {
  GENERAL_OUTPUT_SOURCE_POWERMODING = 0,
  GENERAL_OUTPUT_SOURCE_CALCDATA,
  GENERAL_OUTPUT_SOURCE_CALCDATA_PREFERRED,
  GENERAL_OUTPUT_SOURCE_POWERMODING_PREFERRED,
  GENERAL_OUTPUT_SOURCE_AND,
  GENERAL_OUTPUT_SOURCE_OR,
  GENERAL_OUTPUT_SOURCE_MAX
}general_output_source_t;

typedef enum {
  GENERAL_OUTPUT_TRANSITION_NONE = 0,
  GENERAL_OUTPUT_TRANSITION_FORCE_ON,
  GENERAL_OUTPUT_TRANSITION_FORCE_OFF,
  GENERAL_OUTPUT_TRANSITION_HOLD,
  GENERAL_OUTPUT_TRANSITION_MAX
}general_output_transition_action_t;

typedef struct {
    ecu_powermoding_mode_mask_t from_modes;
    ecu_powermoding_mode_mask_t to_modes;
    bool initial;
    general_output_transition_action_t action;
    time_delta_us_t duration;
}general_output_transition_t;

typedef struct {
    ecu_powermoding_mode_mask_t valid_modes;
    ecu_powermoding_mode_mask_t active_modes;
    general_output_transition_t transitions[GENERAL_OUTPUT_TRANSITIONS_MAX];
}general_output_powermoding_config_t;

typedef struct {
    float threshold_on;
    float threshold_off;
    bool inverted;
}general_output_calcdata_config_t;

typedef enum {
  GENERAL_OUTPUT_FEEDBACK_DISABLED = 0,
  GENERAL_OUTPUT_FEEDBACK_GPIO,
  GENERAL_OUTPUT_FEEDBACK_CALCDATA,
  GENERAL_OUTPUT_FEEDBACK_MAX
}general_output_feedback_source_t;

typedef struct {
    general_output_feedback_source_t source;
    ecu_gpio_input_pin_t input_pin;
    ecu_gpio_input_type_t input_type;
    bool inverted;
    float voltage_threshold_on;
    float voltage_threshold_off;
    time_delta_us_t delay_on;
    time_delta_us_t delay_off;
    time_delta_us_t debounce_time_on;
    time_delta_us_t debounce_time_off;
}general_output_feedback_config_t;

typedef struct {
    bool enabled;
    ecu_gpio_output_pin_t output_pin;
    general_output_mode_t mode;
    general_output_pwm_config_t pwm;
    general_output_frequency_config_t frequency;
    bool inverted;
    bool failsafe_value;
    time_delta_us_t delay_on;
    time_delta_us_t delay_off;

    general_output_source_t source;
    general_output_powermoding_config_t powermoding;
    general_output_calcdata_config_t calcdata;
    general_output_feedback_config_t feedback;
}general_output_channel_config_t;

typedef struct {
    bool enabled;
    general_output_channel_config_t channels[GENERAL_OUTPUT_CHANNELS_MAX];

    uint32_t align ALIGNED_CACHE;
}general_output_config_v1_t ALIGNED_CACHE;

typedef general_output_config_v1_t general_output_config_t;

#endif /* CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_OUTPUT_H_ */
