/*
 * calibration_memory_tables.c
 *
 *  Created on: Dec 26, 2026
 */

#ifdef CORE_CM7
#include "calibration_memory_private.h"
#include "config_tables.h"
#include "config_global_ipc.h"
#include <stddef.h>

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

    memset(view, 0, sizeof(*view));
    switch(address.bitfield.type) {
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON:
        table = &tables->common[address.bitfield.index];
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_BANK:
        if(address.bitfield.instance >= calibration->cylinders.banks_count) {
          header->flags |= ECU_CALIBRATION_MEMORY_FLAG_INACTIVE;
        }
        table = &tables->banks[address.bitfield.instance][address.bitfield.index];
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER:
        if(address.bitfield.instance >= calibration->cylinders.cylinders_count) {
          header->flags |= ECU_CALIBRATION_MEMORY_FLAG_INACTIVE;
        }
        table = &tables->cylinders[address.bitfield.instance][address.bitfield.index];
        break;
      default:
        err = E_PARAM;
        break;
    }
    BREAK_IF(err != E_OK);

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

typedef struct {
    uint8_t *data;
    uint32_t begin;
    uint32_t end;
}ecu_calibration_memory_read_t;

static void read_region(const ecu_calibration_memory_read_t *request, uint32_t offset,
    const void *data, uint32_t bytes)
{
  uint32_t begin = request->begin > offset ? request->begin : offset;
  uint32_t end = request->end < offset + bytes ? request->end : offset + bytes;

  if(begin < end) {
    memcpy(request->data + (begin - request->begin), (const uint8_t *)data + (begin - offset), end - begin);
  }
}

static void read_axis(const ecu_calibration_memory_read_t *request, uint32_t info_offset,
    uint32_t offset, const ecu_config_calcdata_axis_t *axis, const float *points, uint8_t count)
{
  const ecu_core_calcdata_parameter_ref_t *ref = &axis->parameter;
  ecu_calibration_memory_axis_info_t info = {
      .address = ref->address,
      .time = axis->time,
  };

  switch(ref->address) {
    case CALCDATA_ADDRESS_DIRECT:
      info.parameter = ref->direct.id;
      break;
    case CALCDATA_ADDRESS_GLOBAL:
      info.parameter = ref->global;
      break;
    case CALCDATA_ADDRESS_IO:
      info.parameter = ref->io.parameter;
      info.instance_mode = ref->io.instance_mode;
      info.instance = ref->io.instance;
      info.role = ref->io.role;
      info.slot = ref->io.slot;
      info.read_write = ref->io.read_write;
      break;
    case CALCDATA_ADDRESS_BANK:
      info.parameter = ref->bank.parameter;
      info.instance_mode = ref->bank.instance_mode;
      info.instance = ref->bank.instance;
      break;
    case CALCDATA_ADDRESS_CYLINDER:
      info.parameter = ref->cylinder.parameter;
      info.instance_mode = ref->cylinder.instance_mode;
      info.instance = ref->cylinder.instance;
      break;
    default:
      break;
  }

  read_region(request, info_offset, &info, sizeof(info));
  read_region(request, offset, points, count * sizeof(float));
}

error_t ecu_calibration_memory_table_read(const ecu_calibration_memory_view_t *view,
    uint32_t offset, void *data, uint32_t bytes)
{
  const ecu_calibration_memory_header_t *header = &view->header;
  ecu_calibration_memory_read_t request = {
      .data = data,
      .begin = offset,
      .end = offset + bytes,
  };
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(data == NULL || bytes == 0u || bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, err = E_PARAM);
    BREAK_IF_ACTION(offset > sizeof(ecu_calibration_memory_table_t) - bytes, err = E_PARAM);
    memset(data, 0, bytes);
    read_region(&request, 0u, header, sizeof(*header));
    BREAK_IF(view->values == NULL);

    read_axis(&request, offsetof(ecu_calibration_memory_table_t, axis_x_info),
        offsetof(ecu_calibration_memory_table_t, axis_x), &view->config->axis_x, view->axis_x, header->size_x);
    if(view->axis_y != NULL) {
      read_axis(&request, offsetof(ecu_calibration_memory_table_t, axis_y_info),
          offsetof(ecu_calibration_memory_table_t, axis_y), &view->config->axis_y, view->axis_y, header->size_y);
      read_region(&request, offsetof(ecu_calibration_memory_table_t, values_2d), view->values,
          header->size_x * header->size_y * sizeof(float));
    } else {
      read_region(&request, offsetof(ecu_calibration_memory_table_t, values_1d), view->values,
          header->size_x * sizeof(float));
    }

  } while(0);

  return err;
}

static error_t validate_axis(const float *points, uint8_t count, uint32_t offset, const void *data, uint32_t bytes)
{
  float updated[ECU_CALIBRATION_MEMORY_SIZE_MAX];

  memcpy(updated, points, count * sizeof(float));
  memcpy((uint8_t *)updated + offset, data, bytes);

  return ecu_calibration_tables_validate_axis(updated, count);
}

error_t ecu_calibration_memory_table_write(const ecu_calibration_memory_view_t *view,
    const ecu_config_tables_t *tables, uint32_t offset, const void *data, uint32_t bytes)
{
  const ecu_calibration_memory_header_t *header = &view->header;
  const float *target;
  uint32_t count;
  uint32_t destination;
  bool axis = false;
  error_t err;

  do {
    BREAK_IF_ACTION(data == NULL || bytes == 0u || bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, err = E_PARAM);
    BREAK_IF_ACTION(offset % sizeof(float) || bytes % sizeof(float) ||
        offset > sizeof(ecu_calibration_memory_table_t) - bytes, err = E_PARAM);
    BREAK_IF_ACTION(view->values == NULL, err = E_INVALACT);
    BREAK_IF_ACTION(header->flags & (ECU_CALIBRATION_MEMORY_FLAG_INHERITED |
        ECU_CALIBRATION_MEMORY_FLAG_INACTIVE), err = E_INVALACT);

    if(offset >= offsetof(ecu_calibration_memory_table_t, values_2d)) {
      offset -= offsetof(ecu_calibration_memory_table_t, values_2d);
      target = view->values;
      count = header->size_x * header->size_y;
    } else if(offset >= offsetof(ecu_calibration_memory_table_t, values_1d)) {
      offset -= offsetof(ecu_calibration_memory_table_t, values_1d);
      target = view->values;
      count = header->size_y == 0u ? header->size_x : 0u;
    } else if(offset >= offsetof(ecu_calibration_memory_table_t, axis_y)) {
      offset -= offsetof(ecu_calibration_memory_table_t, axis_y);
      target = view->axis_y;
      count = header->size_y;
      axis = true;
    } else if(offset >= offsetof(ecu_calibration_memory_table_t, axis_x)) {
      offset -= offsetof(ecu_calibration_memory_table_t, axis_x);
      target = view->axis_x;
      count = header->size_x;
      axis = true;
    } else {
      err = E_INVALACT;
      break;
    }

    BREAK_IF_ACTION(offset + bytes > count * sizeof(float), err = E_INVALACT);
    if(axis) {
      err = validate_axis(target, count, offset, data, bytes);
      BREAK_IF(err != E_OK);
    }

    destination = (uintptr_t)target - (uintptr_t)tables + offset;
    err = ecu_config_global_write(ECU_CONFIG_TYPE_CALIBRATION, ECU_CONFIG_CALIB_TYPE_TABLES,
        0u, destination, data, bytes);
    if(err == E_OK && axis) {
      ecu_adaptation_axis_changed(target);
    }

  } while(0);

  return err;
}
#endif /* CORE_CM7 */
