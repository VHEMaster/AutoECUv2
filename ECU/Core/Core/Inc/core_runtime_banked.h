/*
 * core_runtime_banked.h
 *
 *  Created on: Jun 5, 2025
 *      Author: VHEMaster
 */

#ifndef CORE_CORE_INC_CORE_RUNTIME_BANKED_H_
#define CORE_CORE_INC_CORE_RUNTIME_BANKED_H_

#include "common.h"
#include "config_engine.h"
#include "interpolation.h"

#include "core_runtime_parameters.h"

typedef struct {
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_aps[ECU_CONFIG_IO_APS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_ect[ECU_CONFIG_IO_ECT_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_ckp[ECU_CONFIG_IO_CKP_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_ops[ECU_CONFIG_IO_OPS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_ots[ECU_CONFIG_IO_OTS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_vss[ECU_CONFIG_IO_VSS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_bps[ECU_CONFIG_IO_BPS_MAX];

    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_coolingfan[ECU_CONFIG_IO_COOLINGFAN_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_ignpower[ECU_CONFIG_IO_IGNPOWER_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_indication[ECU_CONFIG_IO_INDICATION_MAX];
}ecu_core_runtime_banked_global_parameters_ctx_t;

typedef struct {
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_cmp[ECU_CONFIG_IO_CMP_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_egt[ECU_CONFIG_IO_EGT_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_iat[ECU_CONFIG_IO_IAT_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_maf[ECU_CONFIG_IO_MAF_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_map[ECU_CONFIG_IO_MAP_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_tps[ECU_CONFIG_IO_TPS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_fps[ECU_CONFIG_IO_FPS_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *sensors_fts[ECU_CONFIG_IO_FTS_MAX];

    const ecu_core_runtime_global_instance_parameters_ctx_t *devices_stepper[ECU_CONFIG_IO_STEPPER_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *devices_wbo2[ECU_CONFIG_IO_WBO2_MAX];

    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_etc[ECU_CONFIG_IO_ETC_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_vvt[ECU_CONFIG_IO_VVT_MAX];
    const ecu_core_runtime_global_instance_parameters_ctx_t *modules_wgcv[ECU_CONFIG_IO_WGCV_MAX];

}ecu_core_runtime_banked_bank_parameters_ctx_t;

typedef struct {
    ecu_core_runtime_banked_global_parameters_ctx_t global;
    ecu_core_runtime_banked_bank_parameters_ctx_t banks[ECU_BANK_MAX];
}ecu_core_runtime_banked_raw_ctx_t;

typedef struct {
    sMathInterpolateInput ctx;
    bool valid;
}ecu_core_runtime_interpolation_ctx_t;

typedef struct {
    ecu_core_runtime_value_ctx_t value;
    ecu_core_runtime_interpolation_ctx_t interpolation[CALCDATA_RELATION_INPUT_VARIANTED_ITEM_MAX];
}ecu_core_runtime_banked_source_bank_input_ctx_t;

typedef struct {
    ecu_core_runtime_value_ctx_t variants[CALCDATA_OUTPUT_VARIANTED_ITEM_MAX];
}ecu_core_runtime_banked_source_bank_output_ctx_t;

typedef struct {
    float filtered;
    float unfiltered;
}ecu_core_runtime_banked_source_bank_iat_blending_ctx_t;

typedef struct {
    bool blending_valid;
    ecu_core_runtime_banked_source_bank_iat_blending_ctx_t blending[CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX];
    ecu_config_io_iat_t active_type;

}ecu_core_runtime_banked_source_bank_iat_ctx_t;

typedef struct {
    ecu_config_calcdata_setup_air_calc_model_index_t active_index;
    ecu_config_calcdata_setup_air_calc_model_source_type_t active_model;

}ecu_core_runtime_banked_source_bank_air_calc_ctx_t;

typedef struct {
    ecu_core_runtime_banked_source_bank_input_ctx_t inputs[CALCDATA_RELATION_INPUT_SOURCE_MAX];
    ecu_core_runtime_banked_source_bank_output_ctx_t outputs[CALCDATA_OUTPUT_MAX];

    ecu_core_runtime_banked_source_bank_iat_ctx_t data_iat;
    ecu_core_runtime_banked_source_bank_air_calc_ctx_t data_air_calc;
}ecu_core_runtime_banked_source_bank_ctx_t;

typedef struct {
    bool *input_interp_valid_flags[ECU_BANK_MAX * CALCDATA_RELATION_INPUT_SOURCE_MAX * CALCDATA_RELATION_INPUT_VARIANTED_ITEM_MAX];
    bool *output_valid_flags[ECU_BANK_MAX * CALCDATA_OUTPUT_MAX * CALCDATA_OUTPUT_VARIANTED_ITEM_MAX];

    ecu_core_runtime_banked_source_bank_ctx_t banks[ECU_BANK_MAX];
}ecu_core_runtime_banked_source_ctx_t;

typedef struct {
    float pid_rpm_feedback;
    float pid_maf_feedback;
    float pid_feedback;

    math_pid_ctx_t pid_rpm;
    math_pid_ctx_t pid_maf;
}ecu_core_runtime_banked_stepper_bank_ctx_t;

typedef struct {
    float pid_rpm_feedback;
    float pid_maf_feedback;
    float pid_feedback;

    math_pid_ctx_t pid_rpm;
    math_pid_ctx_t pid_maf;
}ecu_core_runtime_banked_etc_bank_ctx_t;

typedef struct {
    ecu_core_runtime_value_ctx_t idle_tps_influence;
    ecu_core_runtime_value_ctx_t idle_aps_influence;
    math_pid_ctx_t pid_rpm;
}ecu_core_runtime_banked_ignition_bank_ctx_t;

typedef struct {
    ecu_core_runtime_banked_stepper_bank_ctx_t stepper;
    ecu_core_runtime_banked_etc_bank_ctx_t etc;
    ecu_core_runtime_banked_ignition_bank_ctx_t ignition;
}ecu_core_runtime_banked_misc_bank_ctx_t;

typedef struct {
    ecu_core_runtime_banked_misc_bank_ctx_t banks[ECU_BANK_MAX];
}ecu_core_runtime_banked_misc_ctx_t;

typedef struct {
    bool banked_initialized;
    uint32_t banked_io_process_index;

    ecu_core_runtime_banked_raw_ctx_t raw;
    ecu_core_runtime_banked_source_ctx_t source;
    ecu_core_runtime_banked_misc_ctx_t misc;
}ecu_core_runtime_banked_ctx_t;

#endif /* CORE_CORE_INC_CORE_RUNTIME_BANKED_H_ */
