/*
 * flash_memory_layout.c
 *
 *  Created on: May 3, 2024
 *      Author: VHEMaster
 */

#include "flash.h"
#include "flash_memory_layout.h"
#include "config_global.h"
#include "config_devices.h"
#include "config_sensors.h"
#include "compiler.h"
#include <stddef.h>

static const flash_mem_layout_block_info_t flash_mem_layout_blocks[ECU_FLASH_BLOCKS_COUNT] = {
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_64K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_64K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
/*
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_128K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_128K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_64K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_64K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
    {
        .sectors_count = ECU_FLASH_BLOCK_SIZE_16K / ECU_FLASH_SECTOR_SIZE,
        .block_size = ECU_FLASH_BLOCK_SIZE_16K,
    },
*/
};

static const flash_mem_layout_section_info_t flash_mem_layout_sections[] = {
    {
        .section_type = FLASH_SECTION_TYPE_ID,
        .section_index = 0,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 0,
        .sector_index = 0,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_HW_FLEXIO,
        .section_index = ECU_DEVICE_FLEXIO_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_FLEXIO,
        .section_index = ECU_DEVICE_FLEXIO_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_MOTOR,
        .section_index = ECU_DEVICE_MOTOR_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_MOTOR,
        .section_index = ECU_DEVICE_MOTOR_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_STEPPER,
        .section_index = ECU_DEVICE_STEPPER_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_WBO2,
        .section_index = ECU_DEVICE_WBO2_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_WBO2,
        .section_index = ECU_DEVICE_WBO2_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 6,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_TCS,
        .section_index = ECU_DEVICE_TCS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 4,
        .sector_index = 7,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_HW_TCS,
        .section_index = ECU_DEVICE_TCS_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 5,
        .sector_index = 0,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_CKP,
        .section_index = ECU_SENSOR_CKP_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_CMP,
        .section_index = ECU_SENSOR_CMP_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_CMP,
        .section_index = ECU_SENSOR_CMP_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_CMP,
        .section_index = ECU_SENSOR_CMP_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_CMP,
        .section_index = ECU_SENSOR_CMP_4,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_EGT,
        .section_index = ECU_SENSOR_EGT_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_EGT,
        .section_index = ECU_SENSOR_EGT_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 6,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_MAF,
        .section_index = ECU_SENSOR_MAF_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 7,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_MAF,
        .section_index = ECU_SENSOR_MAF_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 8,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TPS,
        .section_index = ECU_SENSOR_TPS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 9,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TPS,
        .section_index = ECU_SENSOR_TPS_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 10,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_VSS,
        .section_index = ECU_SENSOR_VSS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 11,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_APS,
        .section_index = ECU_SENSOR_APS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 6,
        .sector_index = 12,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_4,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_5,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_6,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_7,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 6,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_PRESSURE,
        .section_index = ECU_SENSOR_PRESSURE_8,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 7,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 8,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 9,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 10,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_4,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 11,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_5,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 12,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_6,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 13,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_7,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 14,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_SENSOR_TEMPERATURE,
        .section_index = ECU_SENSOR_TEMPERATURE_8,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 7,
        .sector_index = 15,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_MODULE_ETC,
        .section_index = ECU_MODULE_ETC_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_ETC,
        .section_index = ECU_MODULE_ETC_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_VVT,
        .section_index = ECU_MODULE_VVT_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_VVT,
        .section_index = ECU_MODULE_VVT_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_VVT,
        .section_index = ECU_MODULE_VVT_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_VVT,
        .section_index = ECU_MODULE_VVT_4,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_COOLINGFAN,
        .section_index = ECU_MODULE_COOLINGFAN_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 8,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_COOLINGFAN,
        .section_index = ECU_MODULE_COOLINGFAN_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 9,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_IGNPOWER,
        .section_index = ECU_MODULE_IGNPOWER_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 8,
        .sector_index = 10,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_WGCV,
        .section_index = ECU_MODULE_WGCV_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 9,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_WGCV,
        .section_index = ECU_MODULE_WGCV_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 9,
        .sector_index = 2,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_MODULE_GENERAL_INPUT,
        .section_index = ECU_MODULE_GENERAL_INPUT_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 9,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_MODULE_GENERAL_OUTPUT,
        .section_index = ECU_MODULE_GENERAL_OUTPUT_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 9,
        .sector_index = 4,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_COMM_CAN,
        .section_index = ECU_COMM_CAN_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_KWP,
        .section_index = ECU_COMM_KWP_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_ISOTP,
        .section_index = ECU_COMM_ISOTP_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_ISOTP,
        .section_index = ECU_COMM_ISOTP_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_UDS,
        .section_index = ECU_COMM_UDS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_UDS,
        .section_index = ECU_COMM_UDS_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_UDS,
        .section_index = ECU_COMM_UDS_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 6,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_OBD2,
        .section_index = ECU_COMM_OBD2_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 7,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_OBD2,
        .section_index = ECU_COMM_OBD2_2,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 8,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_OBD2,
        .section_index = ECU_COMM_OBD2_3,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 9,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_ROUTER,
        .section_index = ECU_COMM_ROUTER_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 10,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_SIGNALS,
        .section_index = ECU_COMM_SIGNALS_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 11,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_RS422,
        .section_index = ECU_COMM_RS422_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 12,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_LWIPDRV,
        .section_index = ECU_COMM_LWIPDRV_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 13,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_DOIP,
        .section_index = ECU_COMM_DOIP_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 14,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_USB,
        .section_index = ECU_COMM_USB_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 10,
        .sector_index = 15,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_COMM_TUNERSTUDIO,
        .section_index = ECU_COMM_TUNERSTUDIO_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 11,
        .sector_index = 0,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_TIMING_BASE,
        .section_index = ECU_TIMING_BASE_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_TIMING_IGNITION,
        .section_index = ECU_TIMING_IGNITION_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 1,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_TIMING_INJECTION,
        .section_index = ECU_TIMING_INJECTION_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 2,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_TIMING_CYBALANCE,
        .section_index = ECU_TIMING_CYBALANCE_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 3,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_TIMING_KNOCKWINDOW,
        .section_index = ECU_TIMING_KNOCKWINDOW_1,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 4,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_CALIBRATION_IO,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 5,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_CALIBRATION_CYLINDERS,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 6,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_CALIBRATION_CALCDATA,
        .section_length = ECU_FLASH_CALCDATA_SIZE,
        .block_index = 14,
        .sector_index = 0,
        .uses_full_block = false,
    },
    {
        .section_type = FLASH_SECTION_TYPE_CALIBRATION_POWERMODING,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 8,
        .uses_full_block = false,
    },

    {
        .section_type = FLASH_SECTION_TYPE_STORAGE,
        .section_length = ECU_FLASH_SECTOR_SIZE,
        .block_index = 12,
        .sector_index = 9,
    },

    {
        .section_type = FLASH_SECTION_TYPE_CALIBRATION_TABLES,
        .section_length = ECU_FLASH_BLOCK_SIZE_128K,
        .block_index = 13,
        .sector_index = 0,
        .uses_full_block = true,
    },

    {
        .section_type = FLASH_SECTION_TYPE_RUNTIME_CORRECTIONS,
        .section_length = 2u * ECU_FLASH_BLOCK_SIZE_128K,
        .block_index = 32,
        .sector_index = 0,
        .uses_full_block = true,
    },
};

static BSS_SECTION uint16_t flash_mem_layout_section_type_to_section_index[FLASH_SECTION_TYPE_MAX][FLASH_SECTION_INDEX_MAX];
static BSS_SECTION uint32_t flash_mem_layout_section_type_to_address[FLASH_SECTION_TYPE_MAX][FLASH_SECTION_INDEX_MAX];
static BSS_SECTION uint32_t flash_mem_layout_block_index_to_address[ECU_FLASH_BLOCKS_COUNT];

static const flash_mem_layout_t flash_mem_layout = {
    .mem_size = ECU_FLASH_SIZE,
    .sector_size = ECU_FLASH_SECTOR_SIZE,
    .blocks = ITEMSOF(flash_mem_layout_blocks),
    .blocks_info = flash_mem_layout_blocks,
    .blocks_addresses = flash_mem_layout_block_index_to_address,
    .sections = ITEMSOF(flash_mem_layout_sections),
    .sections_info = flash_mem_layout_sections,

    .section_type_max = FLASH_SECTION_TYPE_MAX,
    .section_index_max = FLASH_SECTION_INDEX_MAX,
    .section_type_to_section_layout_count = FLASH_SECTION_TYPE_MAX * FLASH_SECTION_INDEX_MAX,
    .section_type_to_section_layout = (uint16_t *)flash_mem_layout_section_type_to_section_index,
    .section_type_to_addresses = (uint32_t *)flash_mem_layout_section_type_to_address,
};

error_t flash_mem_layout_init(void)
{
  error_t err = E_OK;
  const flash_mem_layout_t *layout = &flash_mem_layout;
  uint16_t index = 0xFFFF;
  uint16_t block_index;
  uint32_t address;

  do {
    for(flash_section_type_t t = 0; t < layout->section_type_max; t++) {
      for(flash_section_index_t i = 0; i < layout->section_index_max; i++) {
        index = ECU_FLASH_SECTION_TYPE_INDEX_TO_LAYOUT(layout, t, i);
        layout->section_type_to_section_layout[index] = 0xFFFF;
        layout->section_type_to_addresses[index] = 0xFFFFFFFF;
      }
    }

    address = 0;
    for(uint32_t b = 0; b < layout->blocks; b++) {
      layout->blocks_addresses[b] = address;
      address += layout->blocks_info[b].block_size;
    }

    BREAK_IF_ACTION(address != layout->mem_size / 2u, err = E_INVALACT);

    for(uint32_t s = 0; s < layout->sections; s++) {
      const flash_mem_layout_section_info_t *section = &layout->sections_info[s];
      uint32_t length = section->section_length;
      uint32_t offset = section->sector_index * layout->sector_size;

      block_index = section->block_index;
      BREAK_IF_ACTION(block_index >= layout->blocks || section->section_type >= layout->section_type_max ||
          section->section_index >= layout->section_index_max || length == 0 || length % layout->sector_size, err = E_INVALACT);
      index = ECU_FLASH_SECTION_TYPE_INDEX_TO_LAYOUT(layout, section->section_type, section->section_index);
      BREAK_IF_ACTION(layout->section_type_to_section_layout[index] != 0xFFFF, err = E_INVALACT);
      address = layout->blocks_addresses[block_index] + offset;

      if(section->uses_full_block) {
        BREAK_IF_ACTION(offset != 0, err = E_INVALACT);
        while(block_index < layout->blocks && length >= layout->blocks_info[block_index].block_size) {
          length -= layout->blocks_info[block_index++].block_size;
        }
        BREAK_IF_ACTION(length != 0, err = E_INVALACT);
      } else {
        BREAK_IF_ACTION(offset + length > layout->blocks_info[block_index].block_size, err = E_INVALACT);
      }

      for(uint32_t i = 0; i < s; i++) {
        const flash_mem_layout_section_info_t *other = &layout->sections_info[i];
        uint32_t start = layout->blocks_addresses[other->block_index] + other->sector_index * layout->sector_size;

        BREAK_IF_ACTION(start < address + section->section_length && address < start + other->section_length, err = E_INVALACT);
      }
      BREAK_IF(err != E_OK);

      layout->section_type_to_addresses[index] = address;
      layout->section_type_to_section_layout[index] = s;
    }
  } while(0);

  return err;
}

error_t flash_mem_layout_get_section_info(const flash_mem_layout_section_info_t **section_info, uint16_t section_type, uint16_t section_index)
{
  error_t err = E_OK;
  uint16_t index, section;
  const flash_mem_layout_t *layout = &flash_mem_layout;

  do {
    BREAK_IF_ACTION(section_info == NULL || section_type >= FLASH_SECTION_TYPE_MAX || section_index >= FLASH_SECTION_INDEX_MAX, err = E_PARAM);

    index = ECU_FLASH_SECTION_TYPE_INDEX_TO_LAYOUT(layout, section_type, section_index);
    section = layout->section_type_to_section_layout[index];
    BREAK_IF_ACTION(section == 0xFFFF, err = E_NOTSUPPORT);

    *section_info = &layout->sections_info[section];

  } while(0);

  return err;
}

error_t flash_mem_layout_get_section_address(uint32_t *address, uint16_t section_type, uint16_t section_index)
{
  error_t err = E_OK;
  uint16_t index;
  uint32_t addr;
  const flash_mem_layout_t *layout = &flash_mem_layout;

  do {
    BREAK_IF_ACTION(address == NULL || section_type >= FLASH_SECTION_TYPE_MAX || section_index >= FLASH_SECTION_INDEX_MAX, err = E_PARAM);

    index = ECU_FLASH_SECTION_TYPE_INDEX_TO_LAYOUT(layout, section_type, section_index);
    addr = layout->section_type_to_addresses[index];
    BREAK_IF_ACTION(addr == 0xFFFFFFF, err = E_NOTSUPPORT);

    *address = addr;

  } while(0);

  return err;
}

error_t flash_mem_layout_get(const flash_mem_layout_t **layout)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(layout == NULL, err = E_PARAM);

    *layout = &flash_mem_layout;

  } while(0);

  return err;
}
