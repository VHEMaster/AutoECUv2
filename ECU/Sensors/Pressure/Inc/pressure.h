/*
 * pressure.h
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#ifndef SENSORS_PRESSURE_INC_PRESSURE_H_
#define SENSORS_PRESSURE_INC_PRESSURE_H_

#include "common.h"
#include "inputs.h"
#include "time.h"
#include "versioned_pressure.h"

#define PRESSURE_FREQ_ITEMS_COUNT    2
#define PRESSURE_FREQ_TIMEOUT_US     (100 * TIME_US_IN_MS)

typedef union {
    uint32_t data;
    struct {
        bool level_low : 1;
        bool level_high : 1;
        bool freq_low : 1;
        bool freq_high : 1;
        bool freq_no_signal : 1;
    }bits;
}pressure_diag_t;

typedef struct {
    float input_value;
    float pressure;
    bool valid;
}pressure_data_t;

typedef struct {
    uint32_t dummy;
}pressure_init_ctx_t;

typedef struct {
    pressure_init_ctx_t init;
    pressure_config_t config;
    bool ready;
    bool configured;
    bool pin_locked;

    input_id_t input_id;

    uint8_t input_freq_index;
    time_us_t input_freq_times[PRESSURE_FREQ_ITEMS_COUNT];
    float input_freq_values[PRESSURE_FREQ_ITEMS_COUNT];

    pressure_data_t data;
    pressure_diag_t diag;

    bool started;
    time_us_t startup_time;
    time_us_t poll_time;
    bool sampled;
    time_us_t freq_last_time;

}pressure_ctx_t;

error_t pressure_init(pressure_ctx_t *ctx, const pressure_init_ctx_t *init_ctx);
error_t pressure_configure(pressure_ctx_t *ctx, const pressure_config_t *config);
error_t pressure_reset(pressure_ctx_t *ctx);

void pressure_loop_slow(pressure_ctx_t *ctx);

error_t pressure_get_value(pressure_ctx_t *ctx, pressure_data_t *data);
error_t pressure_get_diag(pressure_ctx_t *ctx, pressure_diag_t *diag);

#endif /* SENSORS_PRESSURE_INC_PRESSURE_H_ */
