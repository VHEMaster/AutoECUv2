/*
 * calibration_memory_ipc.c
 *
 *  Created on: Dec 26, 2026
 */

#include "calibration_memory_private.h"
#include <stddef.h>

#ifdef CORE_CM7
static volatile uint32_t write_count;

uint32_t ecu_calibration_memory_get_write_count(void)
{
  return write_count;
}

error_t ecu_calibration_memory_access(ecu_calibration_memory_address_t address, uint32_t offset, void *response,
    const void *argument, uint32_t bytes)
{
  ecu_calibration_memory_view_t view;
  const ecu_config_engine_calibration_t *calibration;
  uint32_t size = sizeof(ecu_calibration_memory_table_t);
  error_t err;

  do {
    BREAK_IF_ACTION(bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, err = E_PARAM);

    if(address.bitfield.type >= ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON) {
      err = ecu_adaptation_access(address, offset, response, argument, bytes);
      break;
    }

    BREAK_IF_ACTION(ecu_adaptation_pending(), err = E_AGAIN);
    if(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER) {
      err = ecu_calibration_memory_address_validate(address);
      BREAK_IF(err != E_OK);
      err = ecu_calibration_memory_parameter_access(address.bitfield.index, offset, response, argument, bytes);
      break;
    }

    err = ecu_config_global_get_engine_calibration_config(&calibration);
    BREAK_IF(err != E_OK);
    err = ecu_calibration_memory_resolve(address, calibration, &view);
    BREAK_IF(err != E_OK);

    if(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON &&
        (address.bitfield.index == CALCDATA_TABLE_VE_MAP || address.bitfield.index == CALCDATA_TABLE_VE_TPS)) {
      uint32_t revision = ecu_adaptation_base_revision(address.bitfield.index);

      if(argument == NULL && bytes > 0 && offset <= size && bytes > size - offset) {
        BREAK_IF_ACTION(bytes - (size - offset) > sizeof(revision), err = E_PARAM);
        if(offset < size) {
          err = ecu_calibration_memory_table_read(&view, offset, response, size - offset);
          BREAK_IF(err != E_OK);
        }
        memcpy((uint8_t *)response + size - offset, &revision, bytes - (size - offset));
        break;
      }
      if(argument == NULL && bytes > 0 && offset > size) {
        BREAK_IF_ACTION(offset >= size + sizeof(revision) || bytes > size + sizeof(revision) - offset, err = E_PARAM);
        memcpy(response, (uint8_t *)&revision + (offset - size), bytes);
        break;
      }
      size += sizeof(revision);
    }
    if(argument != NULL) {
      // The table writer already uses ecu_config_global_write and its storage lock.
      err = ecu_calibration_memory_table_write(&view, &calibration->tables, offset, argument, bytes);
    } else if(bytes == 0u) {
      memcpy(response, &size, sizeof(size));
    } else {
      err = ecu_calibration_memory_table_read(&view, offset, response, bytes);
    }

  } while(0);

  if(err == E_OK && argument != NULL && bytes > 0u) {
    write_count++;
  }

  return err;
}
#endif /* CORE_CM7 */

error_t ecu_calibration_memory_get_size(ecu_calibration_memory_address_t address, uint32_t *size)
{
  error_t err;

  do {
    BREAK_IF_ACTION(size == NULL, err = E_PARAM);
    err = ecu_calibration_memory_rpc(address, 0u, size, NULL, 0u);

  } while(0);

  return err;
}

error_t ecu_calibration_memory_get_header(ecu_calibration_memory_address_t address,
    ecu_calibration_memory_header_t *header)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER, err = E_PARAM);
    err = ecu_calibration_memory_read(address, 0u, header, sizeof(*header));

  } while(0);

  return err;
}

error_t ecu_calibration_memory_get_indices(ecu_calibration_memory_address_t address,
    ecu_calibration_memory_indices_t *indices)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER, err = E_PARAM);
    err = ecu_calibration_memory_read(address, offsetof(ecu_calibration_memory_header_t, indices),
        indices, sizeof(*indices));

  } while(0);

  return err;
}

error_t ecu_calibration_memory_read(ecu_calibration_memory_address_t address,
    uint32_t offset, void *data, uint32_t bytes)
{
  error_t err;

  do {
    BREAK_IF_ACTION(data == NULL || bytes == 0u || bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, err = E_PARAM);
    err = ecu_calibration_memory_rpc(address, offset, data, NULL, bytes);

  } while(0);

  return err;
}

error_t ecu_calibration_memory_write(ecu_calibration_memory_address_t address,
    uint32_t offset, const void *data, uint32_t bytes)
{
  error_t err;

  do {
    BREAK_IF_ACTION(data == NULL || bytes == 0u || bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, err = E_PARAM);
    err = ecu_calibration_memory_rpc(address, offset, NULL, data, bytes);

  } while(0);

  return err;
}
