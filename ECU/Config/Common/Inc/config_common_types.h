/*
 * config_common_types.h
 *
 *  Created on: Nov 16, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_COMMON_INC_CONFIG_COMMON_TYPES_H_
#define CONFIG_COMMON_INC_CONFIG_COMMON_TYPES_H_

#include "common.h"

#define ECU_ENTITY_NONE           (255)

#define ECU_ENTITY_TYPE_MAX       (16)
#define ECU_ENTITY_INSTANCE_MAX   (8)

#define ECU_COMMON_READ_WRITE_MAX (2)

#define ECU_CALCDATA_PARAMETERS_READ_MAX  ( \
    (ECU_CALCDATA_GLOBAL_READ_PARAM_MAX)  + \
    (ECU_CALCDATA_BANK_READ_PARAM_MAX * ECU_BANK_MAX))

#define ECU_CALCDATA_PARAMETERS_WRITE_MAX ( \
    (ECU_CALCDATA_GLOBAL_WRITE_PARAM_MAX) + \
    (ECU_CALCDATA_BANK_WRITE_PARAM_MAX * ECU_BANK_MAX))

#define ECU_CALCDATA_PARAMETERS_MAX (     \
    (ECU_CALCDATA_PARAMETERS_READ_MAX)  + \
    (ECU_CALCDATA_PARAMETERS_WRITE_MAX))

typedef enum {
  ECU_COMMON_READ = 0,
  ECU_COMMON_WRITE
}ecu_config_common_read_write_t;

typedef uint8_t ecu_config_common_entity_type_t;
typedef uint32_t ecu_config_common_entity_instance_t;
typedef uint32_t ecu_config_common_entity_parameter_t;

typedef enum {
  ECU_COMMON_OVERALL_SOURCE_SIMULATED = 0,
  ECU_COMMON_OVERALL_SOURCE_DIAG,
  ECU_COMMON_OVERALL_SOURCE_EXTERNAL,
  ECU_COMMON_OVERALL_SOURCE_INTERNAL,
  ECU_COMMON_OVERALL_SOURCE_FINAL,
  ECU_COMMON_OVERALL_SOURCE_MAX,
}ecu_config_common_overall_source_t;

typedef enum {
  ECU_COMMON_ENTITY_DEVICE = 0,
  ECU_COMMON_ENTITY_SENSOR,
  ECU_COMMON_ENTITY_MODULE,
  ECU_COMMON_ENTITY_TIMING,
  ECU_COMMON_ENTITY_CALCDATA,
  ECU_COMMON_ENTITY_MAX
}ecu_config_common_entity_t;

typedef enum {
  ECU_CALCDATA_TYPE_GLOBAL = 0,
  ECU_CALCDATA_TYPE_BANK,
  ECU_CALCDATA_TYPE_CYLINDER,
  ECU_CALCDATA_TYPE_MAX
}ecu_calcdata_type_t;

typedef enum {
  ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW = 0, // kg/h
  ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE, // bar
  ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG,
  ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL, // s
  ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT, // s
  ECU_CALCDATA_GLOBAL_READ_PARAM_MAX
}ecu_calcdata_global_read_params_t;

typedef enum {
  ECU_CALCDATA_GLOBAL_WRITE_PARAM_MAX = 0
}ecu_calcdata_global_write_params_t;

typedef enum {
  ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD = 0,
  ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE, // mg/cylinder cycle
  ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW, // kg/h
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION,
  ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS, // mg/cylinder cycle
  ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_BLENDING,
  ECU_CALCDATA_BANK_READ_PARAM_IAT_DIRECT_INFLUENCE,
  ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY,
  ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE,
  ECU_CALCDATA_BANK_READ_PARAM_AIR_TO_FUEL_RATIO,
  ECU_CALCDATA_BANK_READ_PARAM_INJECTION_PHASE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_IGNITION_ADVANCE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_INJECTION_PHASE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_POS_INJ_INFLUENCE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_LARGE_INJ_CHARGE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_INJ_DURATION,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_DURATION,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_ADVANCE,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_CORR,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_TIME,
  ECU_CALCDATA_BANK_READ_PARAM_STARTUP_ECON_BYPASS_TIME,
  ECU_CALCDATA_BANK_READ_PARAM_WARMUP_IDLE_INJ_CORR,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_L,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_H,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_INITIAL_IGNITION_ADVANCE,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_TPS_IGNITION_CTRL,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_P,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_I,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_D,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_P,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_I,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_D,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_P,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_I,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_D,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_P,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_I,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_D,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_P,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_I,
  ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_D,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_STOPPED_POS,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNDOWN_POS,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_IDLE_TARGET_POS,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNNING_POS,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNUP_MOVE_TIME,
  ECU_CALCDATA_BANK_READ_PARAM_ETC_APS_IGNITION_CTRL,
  ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNDOWN_POS,
  ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_STARTUP_POS,
  ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_IDLE_TARGET_POS,
  ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME,
  ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START,
  ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END,
  ECU_CALCDATA_BANK_READ_PARAM_MAX,
}ecu_calcdata_bank_read_params_t;

typedef enum {
  ECU_CALCDATA_BANK_WRITE_PARAM_MAX = 0
}ecu_calcdata_bank_write_params_t;

typedef struct {
    uint32_t param_first_index;
}ecu_config_common_shareable_layout_instance_readwrite_ctx_t;

typedef struct {
    ecu_runtime_param_index_t params_count;
}ecu_config_common_shareable_layout_type_readwrite_ctx_t;

typedef struct {
    ecu_config_common_shareable_layout_instance_readwrite_ctx_t readwrite[ECU_COMMON_READ_WRITE_MAX];
}ecu_config_common_shareable_layout_instance_ctx_t;

typedef struct {
    ecu_config_common_entity_instance_t instance_limit;
    ecu_config_common_entity_instance_t instance_count;
    ecu_config_common_shareable_layout_type_readwrite_ctx_t readwrite[ECU_COMMON_READ_WRITE_MAX];
    ecu_config_common_shareable_layout_instance_ctx_t instances[ECU_ENTITY_INSTANCE_MAX];
}ecu_config_common_shareable_layout_type_ctx_t;

typedef struct {
    ecu_config_common_entity_type_t type_limit;
    ecu_config_common_entity_type_t type_count;
    ecu_config_common_shareable_layout_type_ctx_t types[ECU_ENTITY_TYPE_MAX];
}ecu_config_common_shareable_layout_entity_ctx_t;

typedef struct {

    ecu_config_common_entity_t entity_limit;
    ecu_config_common_entity_t entity_count;
    ecu_config_common_shareable_layout_entity_ctx_t entities[ECU_COMMON_ENTITY_MAX];
}ecu_config_common_shareable_layout_source_ctx_t;

typedef struct {
    uint32_t source_stride_bytes;
    ecu_config_common_overall_source_t sources_limit;
    ecu_config_common_overall_source_t sources_count;
    ecu_config_common_entity_parameter_t source_capacity;
    ecu_config_common_shareable_layout_source_ctx_t source;
}ecu_config_common_shareable_layout_ctx_t;

#pragma pack(push, 1)
typedef union {
  uint32_t id;
  struct {
    ecu_config_common_entity_parameter_t parameter : 16;
    ecu_config_common_entity_instance_t instance : 5;
    ecu_config_common_entity_type_t type : 5;
    ecu_config_common_read_write_t read_write : 1;
    bool supported : 1;
    ecu_config_common_entity_t entity : 4;
  }bitfield;
}ecu_config_parameter_id_t;
#pragma pack(pop)

typedef struct {
    ecu_config_parameter_id_t id;
    ecu_core_runtime_value_ctx_t value;
}ecu_config_common_external_parameter_t;

#endif /* CONFIG_COMMON_INC_CONFIG_COMMON_TYPES_H_ */
