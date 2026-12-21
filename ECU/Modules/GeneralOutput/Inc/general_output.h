/*
 * general_output.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef MODULES_GENERALOUTPUT_INC_GENERAL_OUTPUT_H_
#define MODULES_GENERALOUTPUT_INC_GENERAL_OUTPUT_H_

#include "versioned_general_output.h"

typedef struct {
    bool value;
    bool valid;
}general_output_value_t;

typedef struct {
    general_output_value_t active;
    ecu_core_runtime_value_ctx_t feedback;
    general_output_value_t calcdata;
    general_output_value_t powermoding;
    bool transition_active;
    bool requested;
    bool failsafe_active;
    bool force_active;
}general_output_data_t;

typedef struct {
    bool output_drive_error;
    bool feedback_input_error;
    bool feedback_on_error;
    bool feedback_off_error;
}general_output_diag_t;

typedef struct {
    ecu_core_runtime_value_ctx_t value;
    ecu_core_runtime_value_ctx_t force;
    ecu_core_runtime_value_ctx_t feedback;
}general_output_inputs_t;

typedef struct {
    uint32_t phase;
    uint32_t increment;
    uint32_t threshold;
    uint32_t next_threshold;
}general_output_dds_t;

typedef struct {
    general_output_inputs_t inputs;
    general_output_dds_t dds;
    general_output_data_t data;
    general_output_diag_t diag;
    input_id_t feedback_id;
    bool feedback_locked;
    bool feedback_wait;
    bool mismatch;
    time_us_t feedback_time;
    time_us_t mismatch_time;
    output_id_t output_id;
    bool locked;
    bool drive_ready;
    bool normal;
    bool pending;
    time_us_t pending_time;
    time_us_t transition_time;
    time_delta_us_t transition_duration;
    ecu_powermoding_mode_mask_t hold_modes;
}general_output_channel_ctx_t;

typedef struct {
    general_output_config_t config;
    general_output_channel_ctx_t channels[GENERAL_OUTPUT_CHANNELS_MAX];
    ecu_powermoding_mode_t previous_mode;
    bool mode_seen;
    uint32_t active_mask;
    uint32_t dds_mask;
    bool ready;
    bool configured;
}general_output_ctx_t;

error_t general_output_init(general_output_ctx_t *ctx);
error_t general_output_configure(general_output_ctx_t *ctx, const general_output_config_t *config);
error_t general_output_reset(general_output_ctx_t *ctx);
void general_output_loop_fast(general_output_ctx_t *ctx);
void general_output_loop_slow(general_output_ctx_t *ctx);
error_t general_output_get_data(const general_output_ctx_t *ctx, uint32_t channel, general_output_data_t *data);
error_t general_output_get_diag(const general_output_ctx_t *ctx, uint32_t channel, general_output_diag_t *diag);

#endif /* MODULES_GENERALOUTPUT_INC_GENERAL_OUTPUT_H_ */
