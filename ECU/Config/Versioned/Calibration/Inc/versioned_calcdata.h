/*
 * versioned_calcdata.h
 *
 *  Created on: Feb 11, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_H_
#define CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_H_

#include "common.h"
#include "versioned_calcdata_tables.h"
#include "versioned_corrections.h"
#include "config_common_types.h"

#define CALCDATA_MULTIMAP_OVERRIDES_MAX 16
#define CALCDATA_SOURCE_POLICIES_MAX 1024

typedef enum {
  ECU_CONFIG_CALCDATA_VERSION_V1 = 0,
  ECU_CONFIG_CALCDATA_VERSION_MAX
}ecu_config_calcdata_versions_t;

typedef enum {
  CALCDATA_IAT_MODEL_CHARGE = 0,
  CALCDATA_IAT_MODEL_MAF,
  CALCDATA_IAT_MODEL_MAX
}ecu_config_calcdata_iat_model_t;

typedef enum {
  CALCDATA_IAT_ALPHA_BLENDING_FILTER_1 = 0,
  CALCDATA_IAT_ALPHA_BLENDING_FILTER_2,
  CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX
}ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t;

typedef enum {
  CALCDATA_AIR_CALC_MODEL_INDEX_1 = 0,
  CALCDATA_AIR_CALC_MODEL_INDEX_2,
  CALCDATA_AIR_CALC_MODEL_INDEX_3,
  CALCDATA_AIR_CALC_MODEL_INDEX_4,
  CALCDATA_AIR_CALC_MODEL_INDEX_MAX
}ecu_config_calcdata_setup_air_calc_model_index_t;

typedef enum {
  CALCDATA_AIR_CALC_MODEL_SOURCE_NONE = 0,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAP,
  CALCDATA_AIR_CALC_MODEL_SOURCE_TPS,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAF,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAP_TPS,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAP_MAF,
  CALCDATA_AIR_CALC_MODEL_SOURCE_TPS_MAF,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAP_TPS_MAF,
  CALCDATA_AIR_CALC_MODEL_SOURCE_MAX
}ecu_config_calcdata_setup_air_calc_model_source_type_t;

typedef enum {
  CALCDATA_ECT_CALC_MODEL_MEAN = 0,
  CALCDATA_ECT_CALC_MODEL_MAXIMAL,
  CALCDATA_ECT_CALC_MODEL_RMS,
  CALCDATA_ECT_CALC_MODEL_MAX
}ecu_config_calcdata_setup_ect_calc_model_t;

typedef enum {
  CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_NONE = 0,
  CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_RECALC,
  CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_TABLE,
  CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_MAX,
}ecu_config_calcdata_setup_air_calc_model_iat_direct_influence_source_t;

typedef enum {
  CALCDATA_IDLE_POS_FLAG_MODE_NONE = 0,
  CALCDATA_IDLE_POS_FLAG_MODE_TPS,
  CALCDATA_IDLE_POS_FLAG_MODE_APS,
  CALCDATA_IDLE_POS_FLAG_MODE_MAP,
  CALCDATA_IDLE_POS_FLAG_MODE_MAF,
  CALCDATA_IDLE_POS_FLAG_MODE_MAX
}ecu_config_calcdata_setup_idle_pos_flag_mode_t;

typedef enum {
  CALCDATA_IDLE_IGN_CTRL_SRC_NONE = 0,
  CALCDATA_IDLE_IGN_CTRL_SRC_TPS,
  CALCDATA_IDLE_IGN_CTRL_SRC_APS,
  CALCDATA_IDLE_IGN_CTRL_SRC_MAX
}ecu_config_calcdata_setup_idle_ign_ctrl_src_t;

typedef enum {
  CALCDATA_IDLE_REGULATOR_NONE = 0,
  CALCDATA_IDLE_REGULATOR_STEPPER,
  CALCDATA_IDLE_REGULATOR_ETC,
  CALCDATA_IDLE_REGULATOR_MAX
}ecu_config_calcdata_setup_idle_regulator_mode_t;

typedef struct {
    float volume;
    float low_pass;
}ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_t;

typedef struct {
    ecu_config_calcdata_iat_model_t model;
    ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_t filters[CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX];
}ecu_config_calcdata_setup_iat_sensor_alpha_blending_t;

typedef struct {
    ecu_config_calcdata_setup_iat_sensor_alpha_blending_t alpha_blending;
}ecu_config_calcdata_setup_iat_sensor_t;

typedef struct {
    ecu_config_calcdata_setup_iat_sensor_t sensors[ECU_CONFIG_IO_IAT_MAX];
}ecu_config_calcdata_setup_iat_t;

typedef struct {
    ecu_config_calcdata_setup_ect_calc_model_t calc_model;
    float rms_min;
}ecu_config_calcdata_setup_ect_t;

typedef struct {
    ecu_config_calcdata_setup_air_calc_model_iat_direct_influence_source_t direct_type;
}ecu_config_calcdata_setup_air_calc_model_iat_influence_t;

typedef struct {
    ecu_config_calcdata_setup_air_calc_model_iat_influence_t iat_influence;
    ecu_config_calcdata_setup_air_calc_model_source_type_t model;
}ecu_config_calcdata_setup_air_calc_model_source_t;

typedef struct {
    float air_temperature;
    float absolute_pressure;
}ecu_config_calcdata_setup_air_calc_model_air_conditions_t;

typedef struct {
    ecu_config_calcdata_setup_air_calc_model_air_conditions_t normal_conditions;
    ecu_config_calcdata_setup_air_calc_model_source_t sources[CALCDATA_AIR_CALC_MODEL_INDEX_MAX];
}ecu_config_calcdata_setup_air_calc_model_t;

typedef struct {
    ecu_config_calcdata_setup_idle_regulator_mode_t regulator_mode;
    bool use_reg_pid_rpm;
    bool use_reg_pid_maf;
    bool use_ign_pid_rpm;

    float reg_pid_rpm_min;
    float reg_pid_rpm_max;
    float reg_pid_maf_min;
    float reg_pid_maf_max;
    float reg_pid_min;
    float reg_pid_max;
    float ign_pid_rpm_min;
    float ign_pid_rpm_max;

    ecu_config_calcdata_setup_idle_ign_ctrl_src_t ignition_ctrl_source;
    ecu_config_calcdata_setup_idle_pos_flag_mode_t pos_flag_mode;
    bool use_initial_ign_advance;
    float pos_flag_thr_l;
    float pos_flag_thr_h;
}ecu_config_calcdata_setup_idle_t;

typedef struct {
    float runup_rpm_threshold_low;
    float runup_rpm_threshold_high;
    float large_revs;
    float large_to_small_trans_revs;
    float transition_reset;
}ecu_config_calcdata_setup_startup_t;

typedef struct {
    ecu_config_calcdata_setup_iat_t iat_model;
    ecu_config_calcdata_setup_ect_t ect_model;
    ecu_config_calcdata_setup_air_calc_model_t air_calc_model;
    ecu_config_calcdata_setup_idle_t idle;
    ecu_config_calcdata_setup_startup_t startup;
    ecu_core_runtime_value_ctx_t injection_mass_failsafe;
}ecu_config_calcdata_setup_t;

typedef enum {
  CALCDATA_SOURCE_EXTERNAL_PREFERRED = 0,
  CALCDATA_SOURCE_INTERNAL_ONLY,
  CALCDATA_SOURCE_EXTERNAL_ONLY,
  CALCDATA_SOURCE_INTERNAL_PREFERRED,
  CALCDATA_SOURCE_MAX
}ecu_config_calcdata_source_policy_t;

typedef struct {
    // Indexed by the common runtime layout (source_index[rw] + parameter).
    uint8_t parameters[CALCDATA_SOURCE_POLICIES_MAX];
}ecu_config_calcdata_source_policies_t;

STATIC_ASSERT(sizeof(ecu_config_calcdata_source_policies_t) == CALCDATA_SOURCE_POLICIES_MAX,
    "CalcData source policy layout");

typedef struct {
    uint32_t count;
    ecu_config_calcdata_multimap_override_t overrides[CALCDATA_MULTIMAP_OVERRIDES_MAX];
}ecu_config_calcdata_multimap_config_t;

typedef enum {
  CALCDATA_CALIBRATION_TYPE_NONE,
  CALCDATA_CALIBRATION_TYPE_ADDITIVE,
  CALCDATA_CALIBRATION_TYPE_MULTIPLICATIVE,
  CALCDATA_CALIBRATION_TYPE_MAX
}ecu_config_adaptation_type_t;

typedef struct {
    float confirmed_threshold;
    float cell_window;
    uint32_t inherit_axes;
    ecu_config_calibration_table_index_t calibration_table_index;
    ecu_config_calcdata_table_common_t base;
    ecu_config_adaptation_type_t type;
    float axis_x[32];
    float axis_y[32];
}ecu_config_adaptation_t;

typedef struct {
    ecu_config_adaptation_t common;
    ecu_config_adaptation_t bank[CALCDATA_ADAPTATION_BANK_MAX][ECU_BANK_MAX];
    ecu_config_adaptation_t cylinder[CALCDATA_ADAPTATION_CYLINDER_MAX][ECU_CYLINDER_MAX];
}ecu_config_adaptations_t;

typedef struct {
    ecu_config_calcdata_source_policies_t source_policies;
    ecu_config_calcdata_tables_t tables;
    ecu_config_calcdata_setup_t setup;
    uint32_t multimaps_count;
    ecu_config_calcdata_multimap_config_t multimaps[CALCDATA_MULTIMAP_MAX - 1];

    ecu_config_adaptations_t adaptations;
    uint32_t align ALIGNED_CACHE;
}ecu_config_calcdata_v1_t ALIGNED_CACHE;

typedef ecu_config_calcdata_v1_t ecu_config_calcdata_t;

#endif /* CONFIG_VERSIONED_CALIBRATION_INC_VERSIONED_CALCDATA_H_ */
