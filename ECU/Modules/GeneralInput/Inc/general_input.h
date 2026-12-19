/*
 * general_input.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef MODULES_GENERALINPUT_INC_GENERAL_INPUT_H_
#define MODULES_GENERALINPUT_INC_GENERAL_INPUT_H_

#include "versioned_general_input.h"

typedef struct {
    ecu_core_runtime_value_ctx_t value;
}general_input_data_t;

typedef struct {
    bool input_error;
    bool range_error;
}general_input_diag_t;

#define GENERAL_INPUT_PULSES_MAX (4u)
#define GENERAL_INPUT_RMS_POOL_SAMPLES (256u)

typedef struct {
    uint32_t period;
    uint32_t high;
}general_input_pulse_sample_t;

typedef struct {
    general_input_pulse_sample_t samples[GENERAL_INPUT_PULSES_MAX];
    uint32_t count;
    bool error;
}general_input_pulse_buffer_t;

typedef struct {
    general_input_pulse_buffer_t buffer;
    uint32_t timeout;
    uint16_t confirmations;
    uint32_t elapsed;
    uint32_t high;
    bool initialized;
    bool level;
    bool started;
}general_input_capture_t;

typedef struct {
    uint16_t offset;
    uint8_t index;
    uint8_t count;
}general_input_rms_t;

typedef struct {
    general_input_data_t data;
    general_input_diag_t diag;
    general_input_capture_t capture;
    general_input_rms_t rms;
    uint16_t valid_pulses;
    float filtered;
    bool filter_ready;
    ecu_core_runtime_value_ctx_t source;
    input_id_t input_id;
    time_us_t last_sample;
    time_us_t candidate_time;
    bool locked;
    bool candidate;
    bool pending;
    bool comparator;
    bool active;
    bool active_valid;
}general_input_channel_ctx_t;

typedef struct {
    general_input_config_t config;
    general_input_channel_ctx_t channels[GENERAL_INPUT_CHANNELS_MAX];
    float rms_pool[GENERAL_INPUT_RMS_POOL_SAMPLES];
    uint32_t active_mask;
    uint32_t capture_mask;
    bool ready;
    bool configured;
}general_input_ctx_t;

error_t general_input_init(general_input_ctx_t *ctx);
error_t general_input_configure(general_input_ctx_t *ctx, const general_input_config_t *config);
error_t general_input_reset(general_input_ctx_t *ctx);
void general_input_loop_fast(general_input_ctx_t *ctx);
void general_input_loop_slow(general_input_ctx_t *ctx);
error_t general_input_get_data(const general_input_ctx_t *ctx, uint32_t channel, general_input_data_t *data);
error_t general_input_get_diag(const general_input_ctx_t *ctx, uint32_t channel, general_input_diag_t *diag);

#endif /* MODULES_GENERALINPUT_INC_GENERAL_INPUT_H_ */
