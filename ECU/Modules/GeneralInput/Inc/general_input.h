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

typedef struct {
    general_input_data_t data;
    general_input_diag_t diag;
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
    uint32_t active_mask;
    bool ready;
    bool configured;
}general_input_ctx_t;

error_t general_input_init(general_input_ctx_t *ctx);
error_t general_input_configure(general_input_ctx_t *ctx, const general_input_config_t *config);
error_t general_input_reset(general_input_ctx_t *ctx);
void general_input_loop_slow(general_input_ctx_t *ctx);
error_t general_input_get_data(const general_input_ctx_t *ctx, uint32_t channel, general_input_data_t *data);
error_t general_input_get_diag(const general_input_ctx_t *ctx, uint32_t channel, general_input_diag_t *diag);

#endif /* MODULES_GENERALINPUT_INC_GENERAL_INPUT_H_ */
