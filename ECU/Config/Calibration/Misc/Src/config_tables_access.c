/*
 * config_tables_access.c
 *
 *  Created on: Dec 26, 2026
 */

#include "config_tables.h"

error_t ecu_calibration_tables_get_data(const ecu_config_tables_t *tables, ecu_config_tables_table_index_t index,
    uint8_t *size, const float **data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(tables == NULL || size == NULL || data == NULL, err = E_PARAM);
    BREAK_IF_ACTION((uint32_t)index >= ECU_CONFIG_TABLE_MAX, err = E_PARAM);

    if(index < ECU_CONFIG_TABLE_2D_32X32_END) {
      *size = 32;
      *data = (const float *)&tables->tables_2d_32x32[index - ECU_CONFIG_TABLE_2D_32X32_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_2D_16X16_END) {
      *size = 16;
      *data = (const float *)&tables->tables_2d_16x16[index - ECU_CONFIG_TABLE_2D_16X16_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_2D_8X8_END) {
      *size = 8;
      *data = (const float *)&tables->tables_2d_8x8[index - ECU_CONFIG_TABLE_2D_8X8_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_32_END) {
      *size = 32;
      *data = (const float *)&tables->tables_1d_32[index - ECU_CONFIG_TABLE_1D_32_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_16_END) {
      *size = 16;
      *data = (const float *)&tables->tables_1d_16[index - ECU_CONFIG_TABLE_1D_16_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_8_END) {
      *size = 8;
      *data = (const float *)&tables->tables_1d_8[index - ECU_CONFIG_TABLE_1D_8_START];
      break;
    }

    err = E_PARAM;

  } while(0);

  return err;
}

error_t ecu_calibration_tables_validate_axis(const float *points, uint8_t length)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(points == NULL || length < 2u, err = E_PARAM);

    for(uint32_t i = 1; i < length; i++) {
      BREAK_IF_ACTION(!(points[i] > points[i - 1]), err = E_BADVALUE);
    }

  } while(0);

  return err;
}
