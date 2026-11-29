/*
 * temperature.h
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#ifndef SENSORS_TEMPERATURE_INC_TEMPERATURE_H_
#define SENSORS_TEMPERATURE_INC_TEMPERATURE_H_

#include "common.h"
#include "inputs.h"
#include "time.h"
#include "versioned_temperature.h"

typedef union {
    uint32_t data;
    struct {
        bool level_low : 1;
        bool level_high : 1;
    }bits;
}temperature_diag_t;

typedef struct {
    float input_value;
    float temperature;
    bool valid;
}temperature_data_t;

typedef struct {
    uint32_t dummy;
}temperature_init_ctx_t;

typedef struct {
    temperature_init_ctx_t init;
    temperature_config_t config;
    bool ready;
    bool configured;
    bool pin_locked;

    input_id_t input_id;

    temperature_data_t data;
    temperature_diag_t diag;

    bool started;
    time_us_t startup_time;
    time_us_t poll_time;
    time_delta_us_t poll_delta;

}temperature_ctx_t;

error_t temperature_init(temperature_ctx_t *ctx, const temperature_init_ctx_t *init_ctx);
error_t temperature_configure(temperature_ctx_t *ctx, const temperature_config_t *config);
error_t temperature_reset(temperature_ctx_t *ctx);

void temperature_loop_slow(temperature_ctx_t *ctx);

error_t temperature_get_value(temperature_ctx_t *ctx, temperature_data_t *data);
error_t temperature_get_diag(temperature_ctx_t *ctx, temperature_diag_t *diag);

#endif /* SENSORS_TEMPERATURE_INC_TEMPERATURE_H_ */
