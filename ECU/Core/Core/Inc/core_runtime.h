/*
 * core_runtime.h
 *
 *  Created on: Jun 5, 2025
 *      Author: VHEMaster
 */

#ifndef CORE_CORE_INC_CORE_RUNTIME_H_
#define CORE_CORE_INC_CORE_RUNTIME_H_

#include "common.h"
#include "config_engine.h"

#include "core_runtime_parameters.h"
#include "core_runtime_banked.h"

typedef enum {
  ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED   = ECU_COMMON_OVERALL_SOURCE_SIMULATED,
  ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_DIAG        = ECU_COMMON_OVERALL_SOURCE_DIAG,
  ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_EXTERNAL    = ECU_COMMON_OVERALL_SOURCE_EXTERNAL,
  ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL    = ECU_COMMON_OVERALL_SOURCE_INTERNAL,
  ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX,
}ecu_core_runtime_parameters_virtual_source_t;

typedef struct {
    bool rotates_flag;
    bool rundown_flag;
    bool runup_flag;
    bool pos_idle_flag;
    bool rpm_idle_flag;
    bool econ_idle_flag;
    bool idle_flag;

    time_float_s_t runned_time_overall;
    time_float_s_t running_time_current;

    time_us_t calc_tick;
}ecu_core_runtime_global_misc_ctx_t;

typedef struct {
    bool runup;
    bool rundown;
    bool idle_position;
    bool idle_rpm;
    time_float_s_t total;
    time_float_s_t current;
    time_us_t calc_tick_last;
    uint32_t injection_revs_counter;
    uint32_t injection_startup_revs_counter;
}ecu_core_calcdata_global_state_t;

typedef struct {
    math_pid_ctx_t pid_rpm;
    math_pid_ctx_t pid_maf;
}ecu_core_calcdata_idle_state_t;

typedef struct {
    math_pid_ctx_t pid_rpm;
}ecu_core_calcdata_ignition_state_t;

typedef struct {
    ecu_core_calcdata_idle_state_t stepper;
    ecu_core_calcdata_idle_state_t etc;
    ecu_core_calcdata_ignition_state_t ignition;
}ecu_core_calcdata_bank_state_t;

typedef struct {
    ecu_core_calcdata_global_state_t global;
    ecu_core_calcdata_bank_state_t banks[ECU_BANK_MAX];
}ecu_core_calcdata_state_t;

typedef struct {
    bool output_valid;
    bool output_value;
}ecu_core_runtime_global_power_ctx_t;

typedef struct {
    uint32_t banks_count;
    uint32_t cylinders_count;

    ecu_core_runtime_global_parameters_ctx_t parameters;
    ecu_core_runtime_global_parameters_ctx_t parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX];

    ecu_core_runtime_global_misc_ctx_t misc;
    ecu_core_runtime_global_power_ctx_t power;

}ecu_core_runtime_global_ctx_t;

typedef struct {
    float balance_value;
}ecu_core_runtime_cylinder_balance_t;

typedef struct {

}ecu_core_runtime_cylinder_ctx_t;

typedef struct {
    ecu_core_calcdata_state_t state;
    ecu_core_runtime_global_ctx_t global;
    ecu_core_runtime_banked_ctx_t banked;
    ecu_core_runtime_cylinder_ctx_t cylinders[ECU_CYLINDER_MAX];

}ecu_core_runtime_ctx_t;

#endif /* CORE_CORE_INC_CORE_RUNTIME_H_ */
