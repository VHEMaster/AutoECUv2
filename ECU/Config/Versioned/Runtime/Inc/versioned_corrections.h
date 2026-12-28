/*
 * versioned_corrections.h
 *
 *  Created on: Jun 6, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_RUNTIME_INC_VERSIONED_CORRECTIONS_H_
#define CONFIG_VERSIONED_RUNTIME_INC_VERSIONED_CORRECTIONS_H_

#include "common.h"
#include "time.h"

typedef enum {
  CORRECTIONS_CONFIG_VERSION_V1 = 0,
  CORRECTIONS_CONFIG_VERSION_MAX
}ecu_config_corrections_versions_t;

typedef enum {
  ECU_CONFIG_CALIBRATION_TABLE_NONE = -1,
  ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_0,
  ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_1,
  ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_2,
  ECU_CONFIG_CALIBRATION_TABLE_2D_32X32_3,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_0,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_1,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_2,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_3,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_4,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_5,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_6,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_7,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_8,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_9,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_10,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_11,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_12,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_13,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_14,
  ECU_CONFIG_CALIBRATION_TABLE_2D_16X16_15,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_0,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_1,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_2,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_3,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_4,
  ECU_CONFIG_CALIBRATION_TABLE_2D_8X8_5,
  ECU_CONFIG_CALIBRATION_TABLE_MAX
}ecu_config_calibration_table_index_t;

typedef struct {
    float value[32 * 32];
    float confirmation[32 * 32];
    time_delta_ms_t total_time[32 * 32];
    time_delta_ms_t confirmed_time[32 * 32];
}ecu_config_correction_32_t;

typedef struct {
    float value[16 * 16];
    float confirmation[16 * 16];
    time_delta_ms_t total_time[16 * 16];
    time_delta_ms_t confirmed_time[16 * 16];
}ecu_config_correction_16_t;

typedef struct {
    float value[8 * 8];
    float confirmation[8 * 8];
    time_delta_ms_t total_time[8 * 8];
    time_delta_ms_t confirmed_time[8 * 8];
}ecu_config_correction_8_t;

typedef struct {
    ecu_config_correction_32_t tables_32[4];
    ecu_config_correction_16_t tables_16[16];
    ecu_config_correction_8_t tables_8[6];
}ecu_config_corrections_v1_t ALIGNED_CACHE;

typedef ecu_config_corrections_v1_t ecu_config_corrections_t;

#endif /* CONFIG_VERSIONED_RUNTIME_INC_VERSIONED_CORRECTIONS_H_ */
