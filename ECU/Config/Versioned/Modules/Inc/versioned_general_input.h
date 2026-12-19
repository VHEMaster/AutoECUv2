/*
 * versioned_general_input.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_INPUT_H_
#define CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_INPUT_H_

#include "common.h"
#include "config_gpio.h"
#include "time.h"

#define GENERAL_INPUT_CHANNELS_MAX (32u)
#define GENERAL_INPUT_RMS_SAMPLES_MAX (64u)

typedef enum {
  GENERAL_INPUT_CONFIG_VERSION_V1 = 0,
  GENERAL_INPUT_CONFIG_VERSION_MAX
}general_input_config_versions_t;

typedef enum {
  GENERAL_INPUT_PROCESSING_DIGITAL = 0,
  GENERAL_INPUT_PROCESSING_ANALOG,
  GENERAL_INPUT_PROCESSING_PULSE,
  GENERAL_INPUT_PROCESSING_MAX
}general_input_processing_t;

typedef struct {
    float gain;
    float offset;
    float clamp_min;
    float clamp_max;
    float valid_min;
    float valid_max;
}general_input_analog_config_t;

typedef struct {
    float threshold_on;
    float threshold_off;
    time_delta_us_t debounce_time_on;
    time_delta_us_t debounce_time_off;
    bool inverted;
    float value_on;
    float value_off;
}general_input_digital_config_t;

typedef enum {
  GENERAL_INPUT_PULSE_FREQUENCY = 0,
  GENERAL_INPUT_PULSE_DUTYCYCLE,
  GENERAL_INPUT_PULSE_PERIOD,
  GENERAL_INPUT_PULSE_MAX
}general_input_pulse_source_t;

typedef enum {
  GENERAL_INPUT_FILTER_NONE = 0,
  GENERAL_INPUT_FILTER_LPF,
  GENERAL_INPUT_FILTER_RMS,
  GENERAL_INPUT_FILTER_MAX
}general_input_filter_t;

typedef struct {
    general_input_pulse_source_t source;
    general_input_filter_t filter;
    uint8_t rms_samples;
    float lpf_alpha; // Weight of each new period, (0..1]
    uint16_t debounce_samples; // Additional consecutive samples at 20 kHz
    uint16_t valid_pulses;
    bool wait_for_valid_pulses;
    float frequency_min; // Hz
    float frequency_max;
    float dutycycle_min; // 0..1
    float dutycycle_max;
    float gain;
    float offset;
}general_input_pulse_config_t;

typedef struct {
    bool enabled;
    ecu_gpio_input_pin_t input_pin;
    ecu_gpio_input_type_t input_type;
    general_input_processing_t processing;
    general_input_analog_config_t analog;
    general_input_digital_config_t digital;
    general_input_pulse_config_t pulse;
    float failsafe_value;
    bool failsafe_valid;
    time_delta_us_t sample_timeout;
}general_input_channel_config_t;

typedef struct {
    bool enabled;
    general_input_channel_config_t channels[GENERAL_INPUT_CHANNELS_MAX];

    uint32_t align ALIGNED_CACHE;
}general_input_config_v1_t ALIGNED_CACHE;

typedef general_input_config_v1_t general_input_config_t;

#endif /* CONFIG_VERSIONED_MODULES_INC_VERSIONED_GENERAL_INPUT_H_ */
