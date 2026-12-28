/*
 * flash.h
 *
 *  Created on: May 4, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_FLASH_INC_FLASH_H_
#define CONFIG_FLASH_INC_FLASH_H_

#include "common.h"

#define ECU_FLASH_SECTION_HEADER_LENGTH     (sizeof(flash_section_header_t))

typedef uint16_t flash_payload_version_t;

typedef enum {
  FLASH_SECTION_TYPE_EMPTY = 0,

  FLASH_SECTION_TYPE_ID,
  FLASH_SECTION_TYPE_HW_FLEXIO,
  FLASH_SECTION_TYPE_HW_MOTOR,
  FLASH_SECTION_TYPE_HW_STEPPER,
  FLASH_SECTION_TYPE_HW_WBO2,
  FLASH_SECTION_TYPE_HW_TCS,

  FLASH_SECTION_TYPE_SENSOR_CKP,
  FLASH_SECTION_TYPE_SENSOR_CMP,
  FLASH_SECTION_TYPE_SENSOR_EGT,
  FLASH_SECTION_TYPE_SENSOR_MAF,
  FLASH_SECTION_TYPE_SENSOR_TPS,
  FLASH_SECTION_TYPE_SENSOR_VSS,
  FLASH_SECTION_TYPE_SENSOR_APS,
  FLASH_SECTION_TYPE_SENSOR_PRESSURE,
  FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,

  FLASH_SECTION_TYPE_MODULE_ETC,
  FLASH_SECTION_TYPE_MODULE_VVT,
  FLASH_SECTION_TYPE_MODULE_COOLINGFAN,
  FLASH_SECTION_TYPE_MODULE_IGNPOWER,
  FLASH_SECTION_TYPE_MODULE_GENERAL_INPUT,
  FLASH_SECTION_TYPE_MODULE_GENERAL_OUTPUT,
  FLASH_SECTION_TYPE_MODULE_WGCV,

  FLASH_SECTION_TYPE_COMM_CAN,
  FLASH_SECTION_TYPE_COMM_KWP,
  FLASH_SECTION_TYPE_COMM_ISOTP,
  FLASH_SECTION_TYPE_COMM_UDS,
  FLASH_SECTION_TYPE_COMM_OBD2,
  FLASH_SECTION_TYPE_COMM_ROUTER,
  FLASH_SECTION_TYPE_COMM_SIGNALS,
  FLASH_SECTION_TYPE_COMM_RS422,
  FLASH_SECTION_TYPE_COMM_LWIPDRV,
  FLASH_SECTION_TYPE_COMM_DOIP,
  FLASH_SECTION_TYPE_COMM_USB,
  FLASH_SECTION_TYPE_COMM_TUNERSTUDIO,

  FLASH_SECTION_TYPE_TIMING_BASE,
  FLASH_SECTION_TYPE_TIMING_IGNITION,
  FLASH_SECTION_TYPE_TIMING_INJECTION,
  FLASH_SECTION_TYPE_TIMING_CYBALANCE,
  FLASH_SECTION_TYPE_TIMING_KNOCKWINDOW,

  FLASH_SECTION_TYPE_CALIBRATION_IO,
  FLASH_SECTION_TYPE_CALIBRATION_CYLINDERS,
  FLASH_SECTION_TYPE_CALIBRATION_CALCDATA,
  FLASH_SECTION_TYPE_CALIBRATION_POWERMODING,
  FLASH_SECTION_TYPE_CALIBRATION_TABLES,

  FLASH_SECTION_TYPE_RUNTIME_CORRECTIONS,

  FLASH_SECTION_TYPE_STORAGE,
  FLASH_SECTION_TYPE_MAX,
  FLASH_SECTION_TYPE_INVALID = 0xFFFF
}flash_section_type_t;

typedef enum {
  FLASH_SECTION_INDEX_0 = 0,
  FLASH_SECTION_INDEX_1,
  FLASH_SECTION_INDEX_2,
  FLASH_SECTION_INDEX_3,
  FLASH_SECTION_INDEX_4,
  FLASH_SECTION_INDEX_5,
  FLASH_SECTION_INDEX_6,
  FLASH_SECTION_INDEX_7,
  FLASH_SECTION_INDEX_MAX,
  FLASH_SECTION_INDEX_INVALID = 0xFFFF
}flash_section_index_t;

typedef struct {
    uint16_t section_type;
    uint16_t section_index;
    uint16_t payload_version;
    uint16_t pages;
    uint32_t length;
    uint32_t generation;
    uint16_t reserved[7];
    uint16_t crc;
}flash_section_header_t ALIGNED_CACHE;

typedef enum {
  FLASH_COPY_BOTH = 0,
  FLASH_COPY_PRIMARY,
  FLASH_COPY_BACKUP
}flash_copy_t;

void flash_select_copy(flash_copy_t copy, uint32_t generation);
uint32_t flash_read_generation(void);
error_t flash_init(void);
void flash_loop_fast(void);

error_t flash_lock(void);
error_t flash_unlock(void);

error_t flash_section_read(uint16_t section_type, uint16_t section_index, flash_payload_version_t *payload_version, void *payload, uint32_t length);
error_t flash_section_write(uint16_t section_type, uint16_t section_index, flash_payload_version_t payload_version, const void *payload, uint32_t length);
error_t flash_mem_base_address(uint32_t *base_address);
error_t flash_mem_section_address(uint32_t *section_address, uint16_t section_type, uint16_t section_index);
error_t flash_mem_header_len(uint32_t *header_len);

#endif /* CONFIG_FLASH_INC_FLASH_H_ */
