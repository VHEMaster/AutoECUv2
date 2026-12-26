/*
 * calibration_memory_tables.c
 *
 *  Created on: Dec 26, 2026
 */

#ifdef CORE_CM7
#include "calibration_memory_private.h"
#include "config_tables.h"

STATIC_ASSERT(ECU_CONFIG_TABLE_MAX <= ECU_CALIBRATION_MEMORY_INDEX_NONE, "Calibration index width");

static bool table_matches(ecu_calibration_memory_address_t address,
    const ecu_config_calcdata_multimap_override_t *item)
{
  bool matches = false;

  do {
    BREAK_IF(address.bitfield.instance != item->instance);
    switch(address.bitfield.type) {
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON:
        matches = item->type == CALCDATA_TABLE_TYPE_COMMON && address.bitfield.index == item->common;
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK:
        matches = item->type == CALCDATA_TABLE_TYPE_BANK && address.bitfield.index == item->bank;
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER:
        matches = item->type == CALCDATA_TABLE_TYPE_CYLINDER && address.bitfield.index == item->cylinder;
        break;
      default:
        break;
    }
  } while(0);

  return matches;
}

static error_t table_axis(const ecu_config_tables_t *tables, ecu_config_tables_table_index_t index,
    uint8_t size, uint16_t *id, const float **data)
{
  uint8_t length;
  error_t err;

  do {
    BREAK_IF_ACTION(index < ECU_CONFIG_TABLE_1D_32_START, err = E_BADVALUE);
    err = ecu_calibration_tables_get_data(tables, index, &length, data);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(size != length, err = E_BADVALUE);
    *id = index;

  } while(0);

  return err;
}

error_t ecu_calibration_memory_resolve(ecu_calibration_memory_address_t address,
    const ecu_config_engine_calibration_t *calibration, ecu_calibration_memory_view_t *view)
{
  const ecu_config_calcdata_t *config = &calibration->calcdata;
  const ecu_config_calcdata_tables_t *tables = &config->tables;
  const ecu_config_calcdata_multimap_config_t *map;
  const ecu_config_calcdata_table_t *table;
  ecu_calibration_memory_header_t *header = &view->header;
  ecu_config_tables_table_index_t index;
  uint8_t size;
  bool curve;
  error_t err;

  do {
    err = ecu_calibration_memory_address_validate(address);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(config->multimaps_count >= CALCDATA_MULTIMAP_MAX, err = E_BADVALUE);
    BREAK_IF_ACTION((uint32_t)address.bitfield.multimap > config->multimaps_count, err = E_PARAM);

    switch(address.bitfield.type) {
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON:
        table = &tables->common[address.bitfield.index];
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK:
        if(address.bitfield.instance >= calibration->cylinders.banks_count) {
          err = E_PARAM;
          break;
        }
        table = &tables->banks[address.bitfield.instance][address.bitfield.index];
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER:
        if(address.bitfield.instance >= calibration->cylinders.cylinders_count) {
          err = E_PARAM;
          break;
        }
        table = &tables->cylinders[address.bitfield.instance][address.bitfield.index];
        break;
      default:
        err = E_PARAM;
        break;
    }
    BREAK_IF(err != E_OK);

    memset(view, 0, sizeof(*view));
    view->config = table;
    header->requested_multimap = address.bitfield.multimap;
    header->type = (uint8_t)table->type;
    header->indices.table_index = ECU_CALIBRATION_MEMORY_INDEX_NONE;
    header->indices.axis_x_index = ECU_CALIBRATION_MEMORY_INDEX_NONE;
    header->indices.axis_y_index = ECU_CALIBRATION_MEMORY_INDEX_NONE;
    BREAK_IF(table->type == CALCDATA_OUTPUT_TYPE_NONE || table->type == CALCDATA_OUTPUT_TYPE_FAILSAFE);

    curve = table->type == CALCDATA_OUTPUT_TYPE_1D;
    BREAK_IF_ACTION(!curve && table->type != CALCDATA_OUTPUT_TYPE_2D, err = E_BADVALUE);
    index = table->table_index;
    BREAK_IF_ACTION(curve != (index >= ECU_CONFIG_TABLE_1D_32_START), err = E_BADVALUE);
    err = ecu_calibration_tables_get_data(&calibration->tables, index, &header->size_x, &view->values);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(header->size_x > ECU_CALIBRATION_MEMORY_SIZE_MAX, err = E_OVERFLOW);

    if(address.bitfield.multimap != CALCDATA_MULTIMAP_BASE) {
      map = &config->multimaps[address.bitfield.multimap - 1u];
      BREAK_IF_ACTION(map->count > CALCDATA_MULTIMAP_OVERRIDES_MAX, err = E_BADVALUE);
      for(uint32_t i = 0; i < map->count; i++) {
        if(table_matches(address, &map->overrides[i])) {
          BREAK_IF_ACTION(header->resolved_multimap != CALCDATA_MULTIMAP_BASE, err = E_EXISTS);
          index = map->overrides[i].table_index;
          BREAK_IF_ACTION(curve != (index >= ECU_CONFIG_TABLE_1D_32_START), err = E_BADVALUE);
          err = ecu_calibration_tables_get_data(&calibration->tables, index, &size, &view->values);
          BREAK_IF(err != E_OK);
          BREAK_IF_ACTION(size != header->size_x, err = E_BADVALUE);
          header->resolved_multimap = address.bitfield.multimap;
        }
      }
      BREAK_IF(err != E_OK);
      if(header->resolved_multimap == CALCDATA_MULTIMAP_BASE) {
        header->flags |= ECU_CALIBRATION_MEMORY_FLAG_INHERITED;
      }
    }

    header->indices.table_index = index;
    err = table_axis(&calibration->tables, table->axis_x.table_index, header->size_x,
        &header->indices.axis_x_index, &view->axis_x);
    BREAK_IF(err != E_OK);
    if(!curve) {
      header->size_y = header->size_x;
      err = table_axis(&calibration->tables, table->axis_y.table_index, header->size_y,
          &header->indices.axis_y_index, &view->axis_y);
    }

  } while(0);

  return err;
}
#endif /* CORE_CM7 */
