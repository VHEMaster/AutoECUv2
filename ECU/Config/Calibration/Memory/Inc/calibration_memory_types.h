/*
 * calibration_memory_types.h
 *
 *  Created on: Dec 26, 2026
 */

#ifndef CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_TYPES_H_
#define CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_TYPES_H_

#include "common.h"
#include "ecu_types.h"
#include "versioned_calcdata_ids.h"

#define ECU_CALIBRATION_MEMORY_SIZE_MAX 32u
#define ECU_CALIBRATION_MEMORY_BYTES_MAX 512u
#define ECU_CALIBRATION_MEMORY_INDEX_NONE UINT16_MAX
#define ECU_CALIBRATION_MEMORY_FLAG_INHERITED 0x01u
#define ECU_CALIBRATION_MEMORY_FLAG_INACTIVE 0x02u

typedef enum {
  ECU_CALIBRATION_MEMORY_TYPE_PARAMETER = 0,
  ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON,
  ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK,
  ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER,
  ECU_CALIBRATION_MEMORY_TYPE_MAX
}ecu_calibration_memory_type_t;

typedef enum {
  ECU_CALIBRATION_PARAMETER_ENGINE = 0,
  ECU_CALIBRATION_PARAMETER_AIR,
  ECU_CALIBRATION_PARAMETER_IAT,
  ECU_CALIBRATION_PARAMETER_ECT,
  ECU_CALIBRATION_PARAMETER_IDLE,
  ECU_CALIBRATION_PARAMETER_INJECTION,
  ECU_CALIBRATION_PARAMETER_IGNITION,
  ECU_CALIBRATION_PARAMETER_STARTUP,
  ECU_CALIBRATION_PARAMETER_ETC,
  ECU_CALIBRATION_PARAMETER_STEPPER,
  ECU_CALIBRATION_PARAMETER_IO,
  ECU_CALIBRATION_PARAMETER_SENSOR_CKP,
  ECU_CALIBRATION_PARAMETER_SENSOR_CMP,
  ECU_CALIBRATION_PARAMETER_SENSOR_EGT,
  ECU_CALIBRATION_PARAMETER_SENSOR_MAF,
  ECU_CALIBRATION_PARAMETER_SENSOR_TPS,
  ECU_CALIBRATION_PARAMETER_SENSOR_VSS,
  ECU_CALIBRATION_PARAMETER_SENSOR_APS,
  ECU_CALIBRATION_PARAMETER_SENSOR_PRESSURE,
  ECU_CALIBRATION_PARAMETER_SENSOR_TEMPERATURE,
  ECU_CALIBRATION_PARAMETER_MODULE_VVT,
  ECU_CALIBRATION_PARAMETER_MODULE_COOLINGFAN,
  ECU_CALIBRATION_PARAMETER_MODULE_IGNPOWER,
  ECU_CALIBRATION_PARAMETER_MODULE_WGCV,
  ECU_CALIBRATION_PARAMETER_MODULE_GENERAL_INPUT,
  ECU_CALIBRATION_PARAMETER_MODULE_GENERAL_OUTPUT,
  ECU_CALIBRATION_PARAMETER_DEVICE_FLEXIO,
  ECU_CALIBRATION_PARAMETER_DEVICE_MOTOR,
  ECU_CALIBRATION_PARAMETER_DEVICE_WBO2,
  ECU_CALIBRATION_PARAMETER_DEVICE_TCS,
  ECU_CALIBRATION_PARAMETER_TIMING_BASE,
  ECU_CALIBRATION_PARAMETER_TIMING_CYBALANCE,
  ECU_CALIBRATION_PARAMETER_TIMING_KNOCKWINDOW,
  ECU_CALIBRATION_PARAMETER_INJECTION_MASS_FAILSAFE,
  ECU_CALIBRATION_PARAMETER_POWERMODING,
  ECU_CALIBRATION_PARAMETER_COMM_CAN,
  ECU_CALIBRATION_PARAMETER_COMM_SIGNALS,
  ECU_CALIBRATION_PARAMETER_MAX
}ecu_calibration_parameter_t;

typedef union {
  uint32_t value;
  struct {
    uint32_t index : 16;
    uint32_t instance : 8;
    ecu_config_calcdata_multimap_t multimap : 4;
    ecu_calibration_memory_type_t type : 4;
  }bitfield;
}ecu_calibration_memory_address_t;

STATIC_ASSERT(sizeof(ecu_calibration_memory_address_t) == sizeof(uint32_t), "Calibration address layout");

typedef struct {
    uint16_t table_index;
    uint16_t axis_x_index;
    uint16_t axis_y_index;
}ecu_calibration_memory_indices_t;

typedef struct {
    uint8_t type;
    uint8_t size_x;
    uint8_t size_y;
    uint8_t flags;
    ecu_calibration_memory_indices_t indices;
    uint8_t requested_multimap;
    uint8_t resolved_multimap;
}ecu_calibration_memory_header_t;

typedef struct {
    uint32_t address;
    uint32_t time;
    uint32_t parameter;
    uint32_t instance_mode;
    uint32_t instance;
    uint32_t role;
    uint32_t slot;
    uint32_t read_write;
}ecu_calibration_memory_axis_info_t;

typedef struct {
    ecu_calibration_memory_header_t header;
    ecu_calibration_memory_axis_info_t axis_x_info;
    ecu_calibration_memory_axis_info_t axis_y_info;
    float axis_x[ECU_CALIBRATION_MEMORY_SIZE_MAX];
    float axis_y[ECU_CALIBRATION_MEMORY_SIZE_MAX];
    float values_1d[ECU_CALIBRATION_MEMORY_SIZE_MAX];
    float values_2d[ECU_CALIBRATION_MEMORY_SIZE_MAX][ECU_CALIBRATION_MEMORY_SIZE_MAX];
}ecu_calibration_memory_table_t;

STATIC_ASSERT(sizeof(ecu_calibration_memory_header_t) == 12u, "Calibration header layout");
STATIC_ASSERT(sizeof(ecu_calibration_memory_axis_info_t) == 32u, "Calibration axis layout");
STATIC_ASSERT(sizeof(ecu_calibration_memory_table_t) == 4556u, "Calibration page layout");

#endif /* CONFIG_CALIBRATION_MEMORY_INC_CALIBRATION_MEMORY_TYPES_H_ */
