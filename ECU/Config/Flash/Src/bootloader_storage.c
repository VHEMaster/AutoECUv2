/*
 * bootloader_storage.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifdef BOOTLOADER

#include "bootloader_storage.h"
#include "flash_memory_layout.h"
#include "bootloader_layout.h"

_Static_assert(BOOTLOADER_QSPI_SIZE == ECU_FLASH_SIZE, "QSPI size mismatch");
_Static_assert(BOOTLOADER_QSPI_SECTOR_SIZE == ECU_FLASH_SECTOR_SIZE, "QSPI sector size mismatch");
_Static_assert(BOOTLOADER_QSPI_PAGE_SIZE == ECU_FLASH_PAGE_SIZE, "QSPI page size mismatch");

#define BOOTLOADER_STORAGE_MARKER      0x4155544Fu

static qspi_ctx_t *bootloader_storage_ctx;
static BUFFER_DMA ALIGNED_CACHE uint32_t bootloader_storage_buffer[8u];
static BUFFER_DMA ALIGNED_CACHE uint8_t bootloader_storage_qspi_buffer[BOOTLOADER_QSPI_PAGE_SIZE + 2u];

static const uint32_t bootloader_storage_valid_marker[8u] = {
    BOOTLOADER_STORAGE_MARKER,
    ~BOOTLOADER_STORAGE_MARKER,
    BOOTLOADER_STORAGE_MARKER,
    ~BOOTLOADER_STORAGE_MARKER,
    BOOTLOADER_STORAGE_MARKER,
    ~BOOTLOADER_STORAGE_MARKER,
    BOOTLOADER_STORAGE_MARKER,
    ~BOOTLOADER_STORAGE_MARKER,
};

static error_t bootloader_storage_sync(void)
{
  error_t err;

  do {
    qspi_loop_fast(bootloader_storage_ctx);
    err = qspi_sync(bootloader_storage_ctx);
  } while(err == E_AGAIN);

  return err;
}

static error_t bootloader_storage_read(void)
{
  error_t err = qspi_fast_read(bootloader_storage_ctx, ECU_FLASH_BOOTLOADER_VALIDITY_ADDRESS,
      bootloader_storage_buffer, sizeof(bootloader_storage_buffer));

  if(err == E_OK) {
    err = bootloader_storage_sync();
  }
  return err;
}

static error_t bootloader_storage_unlock(error_t err)
{
  error_t unlock_err = qspi_unlock(bootloader_storage_ctx);

  return err == E_OK ? unlock_err : err;
}

error_t bootloader_storage_init(qspi_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(!ctx->initialized, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->init.flash_size != ECU_FLASH_SIZE ||
        ctx->init.erase_sector_size != ECU_FLASH_SECTOR_SIZE ||
        ctx->init.prog_page_size < sizeof(bootloader_storage_buffer), err = E_INVALACT);

    bootloader_storage_ctx = ctx;

  } while(0);

  return err;
}

error_t bootloader_storage_is_valid(bool *valid)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(valid == NULL, err = E_PARAM);
    *valid = false;
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);

    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);

    err = bootloader_storage_read();
    if(err == E_OK) {
      *valid = memcmp(bootloader_storage_buffer, bootloader_storage_valid_marker,
          sizeof(bootloader_storage_buffer)) == 0;
    }
    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}

error_t bootloader_storage_invalidate(void)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);
    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);

    do {
      err = qspi_sector_erase(bootloader_storage_ctx, ECU_FLASH_BOOTLOADER_VALIDITY_ADDRESS);
      BREAK_IF(err != E_OK);
      err = bootloader_storage_sync();
      BREAK_IF(err != E_OK);
      err = bootloader_storage_read();
      BREAK_IF(err != E_OK);

      for(uint32_t i = 0u; i < ITEMSOF(bootloader_storage_buffer); i++) {
        BREAK_IF_ACTION(bootloader_storage_buffer[i] != UINT32_MAX, err = E_BADVALUE);
      }
    } while(0);

    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}

error_t bootloader_storage_complete(void)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);
    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);

    do {
      err = bootloader_storage_read();
      BREAK_IF(err != E_OK);
      for(uint32_t i = 0u; i < ITEMSOF(bootloader_storage_buffer); i++) {
        BREAK_IF_ACTION(bootloader_storage_buffer[i] != UINT32_MAX, err = E_INVALACT);
      }
      BREAK_IF(err != E_OK);

      memcpy(bootloader_storage_buffer, bootloader_storage_valid_marker, sizeof(bootloader_storage_buffer));
      err = qspi_page_write(bootloader_storage_ctx, ECU_FLASH_BOOTLOADER_VALIDITY_ADDRESS,
          bootloader_storage_buffer, sizeof(bootloader_storage_buffer));
      BREAK_IF(err != E_OK);
      err = bootloader_storage_sync();
      BREAK_IF(err != E_OK);
      err = bootloader_storage_read();
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(memcmp(bootloader_storage_buffer, bootloader_storage_valid_marker,
          sizeof(bootloader_storage_buffer)) != 0, err = E_BADVALUE);
    } while(0);

    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}


static bool bootloader_storage_qspi_range_valid(uint32_t address, uint32_t length, bool write)
{
  uint32_t end = write ? BOOTLOADER_QSPI_WRITABLE_END : BOOTLOADER_QSPI_END;

  return address >= BOOTLOADER_QSPI_ADDRESS && address < end &&
      length != 0u && length <= end - address;
}

static error_t bootloader_storage_qspi_read_buffer(uint32_t offset, uint32_t length)
{
  error_t err = qspi_fast_read(bootloader_storage_ctx, offset, bootloader_storage_qspi_buffer, length);

  if(err == E_OK) {
    err = bootloader_storage_sync();
  }
  return err;
}

error_t bootloader_storage_qspi_read(uint32_t address, uint8_t *data, uint16_t length)
{
  error_t err = E_OK;
  uint32_t offset;
  uint32_t prefix;
  uint32_t size;

  do {
    BREAK_IF_ACTION(data == NULL || length > BOOTLOADER_QSPI_PAGE_SIZE ||
        !bootloader_storage_qspi_range_valid(address, length, false), err = E_PARAM);
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);

    offset = address - BOOTLOADER_QSPI_ADDRESS;
    prefix = offset & 1u;
    size = (prefix + length + 1u) & ~1u;
    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);

    err = bootloader_storage_qspi_read_buffer(offset - prefix, size);
    if(err == E_OK) {
      memcpy(data, &bootloader_storage_qspi_buffer[prefix], length);
    }
    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}

error_t bootloader_storage_qspi_write(uint32_t address, const uint8_t *data, uint16_t length)
{
  error_t err = E_OK;
  uint32_t offset;

  do {
    BREAK_IF_ACTION(data == NULL || length > BOOTLOADER_QSPI_PAGE_SIZE ||
        !bootloader_storage_qspi_range_valid(address, length, true) ||
        ((address | length) & 1u) != 0u, err = E_PARAM);
    offset = address - BOOTLOADER_QSPI_ADDRESS;
    BREAK_IF_ACTION((offset % BOOTLOADER_QSPI_PAGE_SIZE) + length > BOOTLOADER_QSPI_PAGE_SIZE, err = E_PARAM);
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);

    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);

    do {
      err = bootloader_storage_qspi_read_buffer(offset, length);
      BREAK_IF(err != E_OK);
      BREAK_IF(memcmp(bootloader_storage_qspi_buffer, data, length) == 0);

      for(uint32_t i = 0u; i < length; i++) {
        BREAK_IF_ACTION(bootloader_storage_qspi_buffer[i] != UINT8_MAX, err = E_INVALACT);
      }
      BREAK_IF(err != E_OK);

      memcpy(bootloader_storage_qspi_buffer, data, length);
      err = qspi_page_write(bootloader_storage_ctx, offset, bootloader_storage_qspi_buffer, length);
      BREAK_IF(err != E_OK);
      err = bootloader_storage_sync();
      BREAK_IF(err != E_OK);
      err = bootloader_storage_qspi_read_buffer(offset, length);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(memcmp(bootloader_storage_qspi_buffer, data, length) != 0, err = E_BADVALUE);

    } while(0);

    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}

error_t bootloader_storage_qspi_erase(uint32_t address)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(!bootloader_storage_qspi_range_valid(address, BOOTLOADER_QSPI_SECTOR_SIZE, true) ||
        (address % BOOTLOADER_QSPI_SECTOR_SIZE) != 0u, err = E_PARAM);
    BREAK_IF_ACTION(bootloader_storage_ctx == NULL, err = E_NOTRDY);

    err = qspi_lock(bootloader_storage_ctx);
    BREAK_IF(err != E_OK);
    err = qspi_sector_erase(bootloader_storage_ctx, address - BOOTLOADER_QSPI_ADDRESS);
    if(err == E_OK) {
      err = bootloader_storage_sync();
    }
    err = bootloader_storage_unlock(err);

  } while(0);

  return err;
}

#endif /* BOOTLOADER */
