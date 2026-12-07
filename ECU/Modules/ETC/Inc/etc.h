/*
 * etc.h
 *
 *  Created on: May 16, 2024
 *      Author: VHEMaster
 */

#ifndef MODULES_ETC_INC_ETC_H_
#define MODULES_ETC_INC_ETC_H_

#include "common.h"
#include "versioned_etc.h"
#include "config_tps.h"
#include "config_motor.h"

#include "powermoding_types.h"
#include "time.h"


#define ETC_TPS_TIMEOUT_US                          (200 * TIME_US_IN_MS)
#define ETC_TPS_PARKING_POSITION_SAMPLES             (8)
#define ETC_TPS_PARKING_POSITION_SAMPLE_PERIOD_US    (5 * TIME_US_IN_MS)

typedef enum {
  ETC_FSM_CONDITION = 0,
  ETC_FSM_DISABLE,
  ETC_FSM_HWSC,
  ETC_FSM_DIAGOFF,
  ETC_FSM_RECONFIGURE,
  ETC_FSM_TPS_WAIT,
  ETC_FSM_PARKING_POSITION_SAMPLING,
  ETC_FSM_MAX
}etc_fsm_t;

typedef enum {
  ETC_POWERMODING_FSM_IDLE = 0,
  ETC_POWERMODING_FSM_OPERATING,
  ETC_POWERMODING_FSM_PARKING,
  ETC_POWERMODING_FSM_PARKING_WAIT,
  ETC_POWERMODING_FSM_PARKING_DISABLE,
  ETC_POWERMODING_FSM_PARKED,
}etc_powermoding_fsm_t;

typedef union {
    uint32_t data;
    struct {
        bool tps_handle_error : 1;
        bool tps_data_validity_error : 1;
        bool tps_pos_validity_error : 1;
        bool tps_diag_error : 1;
        bool motor_handle_error : 1;
        bool motor_pwm_error : 1;
        bool motor_error : 1;
        bool position_reach_failure : 1;
        bool hwsc_failed : 1;
        bool diagoff_failed : 1;
    }bits;
}etc_diag_t;

typedef struct {
    bool enabled;
    bool active;

    float target_position;
    float target_area;
    bool target_by_area;

    float current_position;
    float current_area;

    float parking_position;
    float parking_area;

    float dutycycle;
    float output_voltage;

}etc_data_t;

typedef struct {
    ecu_powermoding_cb_funcs_t powermoding_funcs;
}etc_init_ctx_t;

typedef struct {
    etc_init_ctx_t init;
    etc_config_t config;
    bool ready;
    bool configured;

    etc_fsm_t fsm_process;
    etc_powermoding_fsm_t powermoding_state;
    bool powermoding_requested;
    bool target_allowed;
    time_us_t parking_timestamp;

    etc_diag_t diag;
    etc_data_t data;
    tps_data_t tps_data;

    tps_diag_t tps_diag;
    l9960_diag_t motor_diag;

    float parking_position_sampling;
    uint8_t parking_position_samples;

    math_pid_ctx_t pid_position;
    math_pid_ctx_t pid_speed;

    bool reset_request;
    error_t reset_errcode;
    input_id_t power_voltage_pin;
    float position_current;
    float power_voltage;
    float current_speed;
    float target_speed;
    float spring_target_position;
    int8_t spring_approach_direction;

    time_us_t reset_time;
    time_us_t process_time;
    time_us_t pos_reach_time;

}etc_ctx_t;

error_t etc_init(etc_ctx_t *ctx, const etc_init_ctx_t *init_ctx);
error_t etc_configure(etc_ctx_t *ctx, const etc_config_t *config);
error_t etc_reset(etc_ctx_t *ctx);

error_t etc_set_enabled(etc_ctx_t *ctx, bool enabled);
error_t etc_set_target_position(etc_ctx_t *ctx, float position);
error_t etc_set_target_area(etc_ctx_t *ctx, float geometric_area);

error_t etc_get_data(etc_ctx_t *ctx, etc_data_t *data);
error_t etc_get_diag(etc_ctx_t *ctx, etc_diag_t *diag);

void etc_loop_slow(etc_ctx_t *ctx);
void etc_loop_fast(etc_ctx_t *ctx);


#endif /* MODULES_ETC_INC_ETC_H_ */
