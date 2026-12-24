/*
 * timing_injection.h
 *
 *  Created on: Aug 14, 2024
 *      Author: VHEMaster
 */

#ifndef CORE_CORE_INC_CORE_TIMING_INJECTION_H_
#define CORE_CORE_INC_CORE_TIMING_INJECTION_H_

#include "core.h"
#include "config_engine.h"

typedef struct {
    bool initialized;
    bool inhibited;
    bool scheduled;
    bool injected;
    bool dutycycle_limit_flag;

    float final_phase;
    float time_lag;
    float time_inject;
    time_delta_us_t final_time_pulse;
    float degrees_per_cycle;
    float degrees_before_inject;
    float dutycycle;

    time_tick_t time_start;
    time_tick_t time_end;
    float time_diff;

    timing_base_runtime_cylinder_sequentialed_type_t sequentialed_mode;
}injection_runtime_group_cylinder_ctx_t;

typedef struct {
    bool initialized;

    float phase_banked[ECU_BANK_MAX];
    float phase_requested_banked[ECU_BANK_MAX];
    float phase_mean;
    float lag_time;
    float time_inject_mean;
    float dutycycle_max;
    float dutycycle_mean;
    float enrichment_late_phase;

    float injector_input_pressure[ECU_BANK_MAX];
    float injector_output_pressure[ECU_BANK_MAX];
    float injector_pressure_diff[ECU_BANK_MAX];
    injection_config_perf_calc_strategy_t performance_calc_strategy_banked[ECU_BANK_MAX];

    float injector_input_pressure_mean;
    float injector_output_pressure_mean;
    float injector_pressure_diff_mean;

    injection_runtime_group_cylinder_ctx_t cylinders[ECU_CYLINDER_MAX];
}injection_runtime_group_ctx_t;

typedef struct {
    ecu_core_runtime_value_ctx_t allowed;
    ecu_core_runtime_value_ctx_t injection_phase;
    ecu_core_runtime_value_ctx_t injection_mass;
    ecu_core_runtime_value_ctx_t manifold_pressures[ECU_CONFIG_IO_MAP_MAX];
    ecu_core_runtime_value_ctx_t barometric_pressures[ECU_CONFIG_IO_BPS_MAX];
    ecu_core_runtime_value_ctx_t fuel_pressures[ECU_CONFIG_IO_FPS_MAX];
    ecu_core_runtime_value_ctx_t fuel_temperatures[ECU_CONFIG_IO_FTS_MAX];
}injection_runtime_input_ctx_t;

typedef struct {
    injection_runtime_input_ctx_t input_banked[ECU_BANK_MAX];
    float fuel_factor[ECU_CYLINDER_MAX];

    bool inhibited;
    float power_voltage;
    float signal_prepare_advance;
    injection_runtime_group_ctx_t groups[INJECTION_CONFIG_GROUP_MAX];

    uint32_t process_update_trigger_counter;

}injection_runtime_ctx_t;

typedef struct {
    const ecu_config_engine_calibration_t *calibration_config;

}injection_init_ctx_t;

typedef struct {
    injection_init_ctx_t init;
    injection_config_t config;
    bool ready;
    bool configured;

    input_id_t power_voltage_pin;

    injection_runtime_ctx_t runtime;
    timing_base_data_t timing_base_data;
    time_us_t signal_handle_last;

    ignition_runtime_ctx_t *runtime_ignition;

}injection_ctx_t;

error_t injection_init(injection_ctx_t *ctx, const injection_init_ctx_t *init_ctx);
error_t injection_configure(injection_ctx_t *ctx, const injection_config_t *config);
error_t injection_reset(injection_ctx_t *ctx);

error_t injection_get_runtime_data_ptr(injection_ctx_t *ctx, injection_runtime_ctx_t **runtime_data);

void injection_signal_update_callback(injection_ctx_t *ctx, const timing_base_data_t *timing_base_data);

#endif /* CORE_CORE_INC_CORE_TIMING_INJECTION_H_ */
