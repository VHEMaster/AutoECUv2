/*
 * config_sensors_types.h
 *
 *  Created on: Nov 14, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_SENSORS_TYPES_H_
#define CONFIG_INC_CONFIG_SENSORS_TYPES_H_

#include "common.h"

#define ECU_SENSOR_NONE               (255)

#define ECU_SENSOR_INSTANCE_MAX       (4)

#define ECU_SENSORS_MAX (     \
    ECU_SENSOR_CKP_MAX      + \
    ECU_SENSOR_CMP_MAX      + \
    ECU_SENSOR_ECT_MAX      + \
    ECU_SENSOR_EGT_MAX      + \
    ECU_SENSOR_IAT_MAX      + \
    ECU_SENSOR_MAF_MAX      + \
    ECU_SENSOR_MAP_MAX      + \
    ECU_SENSOR_TPS_MAX      + \
    ECU_SENSOR_VSS_MAX      + \
    ECU_SENSOR_APS_MAX      + \
    ECU_SENSOR_OTS_MAX      + \
    ECU_SENSOR_OPS_MAX)

#define ECU_SENSORS_PARAMETERS_READ_MAX ( \
    (ECU_SENSOR_CKP_READ_PARAM_MAX * ECU_SENSOR_CKP_MAX)        + \
    (ECU_SENSOR_CMP_READ_PARAM_MAX * ECU_SENSOR_CMP_MAX)        + \
    (ECU_SENSOR_ECT_READ_PARAM_MAX * ECU_SENSOR_ECT_MAX)        + \
    (ECU_SENSOR_EGT_READ_PARAM_MAX * ECU_SENSOR_EGT_MAX)        + \
    (ECU_SENSOR_IAT_READ_PARAM_MAX * ECU_SENSOR_IAT_MAX)        + \
    (ECU_SENSOR_MAF_READ_PARAM_MAX * ECU_SENSOR_MAF_MAX)        + \
    (ECU_SENSOR_MAP_READ_PARAM_MAX * ECU_SENSOR_MAP_MAX)        + \
    (ECU_SENSOR_TPS_READ_PARAM_MAX * ECU_SENSOR_TPS_MAX)        + \
    (ECU_SENSOR_VSS_READ_PARAM_MAX * ECU_SENSOR_VSS_MAX)        + \
    (ECU_SENSOR_APS_READ_PARAM_MAX * ECU_SENSOR_APS_MAX)        + \
    (ECU_SENSOR_OTS_READ_PARAM_MAX * ECU_SENSOR_OTS_MAX)        + \
    (ECU_SENSOR_OPS_READ_PARAM_MAX * ECU_SENSOR_OPS_MAX))

#define ECU_SENSORS_PARAMETERS_WRITE_MAX (0)

#define ECU_SENSORS_PARAMETERS_MAX (    \
    (ECU_SENSORS_PARAMETERS_READ_MAX)   + \
    (ECU_SENSORS_PARAMETERS_WRITE_MAX))

typedef uint32_t ecu_sensor_instance_t;

typedef enum {
  ECU_SENSOR_TYPE_CKP = 0,
  ECU_SENSOR_TYPE_CMP,
  ECU_SENSOR_TYPE_ECT,
  ECU_SENSOR_TYPE_EGT,
  ECU_SENSOR_TYPE_IAT,
  ECU_SENSOR_TYPE_MAF,
  ECU_SENSOR_TYPE_MAP,
  ECU_SENSOR_TYPE_TPS,
  ECU_SENSOR_TYPE_VSS,
  ECU_SENSOR_TYPE_APS,
  ECU_SENSOR_TYPE_OTS,
  ECU_SENSOR_TYPE_OPS,
  ECU_SENSOR_TYPE_PRESSURE,
  ECU_SENSOR_TYPE_MAX
}ecu_sensor_type_t;

typedef void (*ecu_sensor_loop_func_t)(void *ctx);

typedef enum {
  ECU_SENSOR_CKP_1,
  ECU_SENSOR_CKP_MAX
}ecu_sensor_ckp_t;

typedef enum {
  ECU_SENSOR_CMP_1 = 0,
  ECU_SENSOR_CMP_2,
  ECU_SENSOR_CMP_3,
  ECU_SENSOR_CMP_4,
  ECU_SENSOR_CMP_MAX
}ecu_sensor_cmp_t;

typedef enum {
  ECU_SENSOR_ECT_1 = 0,
  ECU_SENSOR_ECT_2,
  ECU_SENSOR_ECT_MAX
}ecu_sensor_ect_t;

typedef enum {
  ECU_SENSOR_EGT_1 = 0,
  ECU_SENSOR_EGT_2,
  ECU_SENSOR_EGT_MAX
}ecu_sensor_egt_t;

typedef enum {
  ECU_SENSOR_IAT_1 = 0,
  ECU_SENSOR_IAT_2,
  ECU_SENSOR_IAT_MAX
}ecu_sensor_iat_t;

typedef enum {
  ECU_SENSOR_MAF_1 = 0,
  ECU_SENSOR_MAF_2,
  ECU_SENSOR_MAF_MAX
}ecu_sensor_maf_t;

typedef enum {
  ECU_SENSOR_MAP_1 = 0,
  ECU_SENSOR_MAP_2,
  ECU_SENSOR_MAP_3,
  ECU_SENSOR_MAP_4,
  ECU_SENSOR_MAP_MAX
}ecu_sensor_map_t;

typedef enum {
  ECU_SENSOR_TPS_1 = 0,
  ECU_SENSOR_TPS_2,
  ECU_SENSOR_TPS_MAX
}ecu_sensor_tps_t;

typedef enum {
  ECU_SENSOR_VSS_1 = 0,
  ECU_SENSOR_VSS_MAX
}ecu_sensor_vss_t;

typedef enum {
  ECU_SENSOR_APS_1 = 0,
  ECU_SENSOR_APS_MAX
}ecu_sensor_aps_t;

typedef enum {
  ECU_SENSOR_OTS_1 = 0,
  ECU_SENSOR_OTS_2,
  ECU_SENSOR_OTS_MAX
}ecu_sensor_ots_t;

typedef enum {
  ECU_SENSOR_OPS_1 = 0,
  ECU_SENSOR_OPS_2,
  ECU_SENSOR_OPS_MAX
}ecu_sensor_ops_t;

typedef enum {
  ECU_SENSOR_PRESSURE_1 = 0,
  ECU_SENSOR_PRESSURE_2,
  ECU_SENSOR_PRESSURE_3,
  ECU_SENSOR_PRESSURE_4,
  ECU_SENSOR_PRESSURE_5,
  ECU_SENSOR_PRESSURE_6,
  ECU_SENSOR_PRESSURE_MAX
}ecu_sensor_pressure_t;

#endif /* CONFIG_INC_CONFIG_SENSORS_TYPES_H_ */
