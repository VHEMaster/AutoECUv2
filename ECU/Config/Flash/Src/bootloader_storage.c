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
#define BOOTLOADER_STORAGE_TIMEOUT_MS  1000u

static qspi_ctx_t *bootloader_storage_ctx;
static BUFFER_DMA ALIGNED_CACHE uint32_t bootloader_storage_buffer[8u];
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
  uint32_t started = HAL_GetTick();

  do {
    qspi_loop_fast(bootloader_storage_ctx);
    err = qspi_sync(bootloader_storage_ctx);
    if(err == E_AGAIN && (uint32_t)(HAL_GetTick() - started) >= BOOTLOADER_STORAGE_TIMEOUT_MS) {
      /* Do not release a DMA buffer while the controller might still use it. */
      NVIC_SystemReset();
    }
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
        ctx->init.prog_page_size != BOOTLOADER_QSPI_PAGE_SIZE ||
        ctx->init.flash_dies_count != ECU_FLASH_DIES_COUNT ||
        ctx->init.memory_base_address != BOOTLOADER_QSPI_ADDRESS, err = E_INVALACT);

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


#endif /* BOOTLOADER */
