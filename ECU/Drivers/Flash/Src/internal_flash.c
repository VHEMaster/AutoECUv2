/*
 * internal_flash.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifdef BOOTLOADER

#include "internal_flash.h"

typedef enum {
  INTERNAL_FLASH_ERASE_IDLE = 0,
  INTERNAL_FLASH_ERASE_BANK1,
  INTERNAL_FLASH_ERASE_BANK2,
}internal_flash_erase_state_t;

typedef struct {
    internal_flash_erase_state_t state;
    volatile bool erase_complete;
    volatile bool erase_error;
}internal_flash_ctx_t;

static internal_flash_ctx_t internal_flash_ctx;

static bool internal_flash_range_valid(uint32_t address, uint32_t length)
{
  return address >= BOOTLOADER_CM7_ADDRESS && address < BOOTLOADER_FLASH_END &&
      length != 0u && length <= BOOTLOADER_FLASH_END - address &&
      (address % BOOTLOADER_WORD_SIZE) == 0u && (length % BOOTLOADER_WORD_SIZE) == 0u;
}

static error_t internal_flash_erase_bank(uint32_t bank, uint32_t sector, uint32_t count)
{
  error_t err = E_OK;
  FLASH_EraseInitTypeDef erase = {
      .TypeErase = FLASH_TYPEERASE_SECTORS,
      .Banks = bank,
      .Sector = sector,
      .NbSectors = count,
      .VoltageRange = FLASH_VOLTAGE_RANGE_3,
  };

  internal_flash_ctx.erase_complete = false;
  internal_flash_ctx.erase_error = false;

  if(HAL_FLASHEx_Erase_IT(&erase) != HAL_OK) {
    err = E_HAL;
  }

  return err;
}

error_t internal_flash_erase_start(void)
{
  error_t err = E_OK;
  internal_flash_ctx_t *ctx = &internal_flash_ctx;

  do {
    BREAK_IF_ACTION(ctx->state != INTERNAL_FLASH_ERASE_IDLE, err = E_BUSY);
    BREAK_IF_ACTION(FLASH->OPTSR_CUR & FLASH_OPTSR_SWAP_BANK_OPT, err = E_INVALACT);
    BREAK_IF_ACTION(HAL_FLASH_Unlock() != HAL_OK, err = E_HAL);

    __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_ALL_ERRORS_BANK1 | FLASH_FLAG_EOP_BANK1);
    __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_ALL_ERRORS_BANK2 | FLASH_FLAG_EOP_BANK2);

    ctx->state = INTERNAL_FLASH_ERASE_BANK1;
    err = internal_flash_erase_bank(FLASH_BANK_1, BOOTLOADER_RESERVED_SECTORS,
        BOOTLOADER_BANK_SECTORS - BOOTLOADER_RESERVED_SECTORS);
    if(err != E_OK) {
      ctx->state = INTERNAL_FLASH_ERASE_IDLE;
      (void)HAL_FLASH_Lock();
    }

  } while(0);

  return err;
}

error_t internal_flash_erase_poll(void)
{
  error_t err = E_OK;
  internal_flash_ctx_t *ctx = &internal_flash_ctx;

  do {
    BREAK_IF_ACTION(ctx->state == INTERNAL_FLASH_ERASE_IDLE, err = E_INVALACT);
    BREAK_IF_ACTION(!ctx->erase_complete && !ctx->erase_error, err = E_AGAIN);

    if(ctx->erase_error || HAL_FLASH_GetError() != HAL_FLASH_ERROR_NONE) {
      err = E_HAL;
    } else if(ctx->state == INTERNAL_FLASH_ERASE_BANK1) {
      ctx->state = INTERNAL_FLASH_ERASE_BANK2;
      err = internal_flash_erase_bank(FLASH_BANK_2, 0u, BOOTLOADER_BANK_SECTORS);
      BREAK_IF_ACTION(err == E_OK, err = E_AGAIN);
    }

    ctx->state = INTERNAL_FLASH_ERASE_IDLE;
    if(HAL_FLASH_Lock() != HAL_OK && err == E_OK) {
      err = E_HAL;
    }

    if(SCB->CCR & SCB_CCR_DC_Msk) {
      CacheInvalidate((const void *)(uintptr_t)BOOTLOADER_CM7_ADDRESS,
          BOOTLOADER_FLASH_END - BOOTLOADER_CM7_ADDRESS);
    }
    if(SCB->CCR & SCB_CCR_IC_Msk) {
      SCB_InvalidateICache();
    }

  } while(0);

  return err;
}

error_t internal_flash_write(uint32_t address, const uint8_t *data, uint16_t length)
{
  error_t err = E_OK;
  uint32_t word[BOOTLOADER_WORD_SIZE / sizeof(uint32_t)] ALIGNED_CACHE;
  bool empty;

  do {
    BREAK_IF_ACTION(data == NULL || !internal_flash_range_valid(address, length), err = E_PARAM);
    BREAK_IF_ACTION(internal_flash_ctx.state != INTERNAL_FLASH_ERASE_IDLE, err = E_BUSY);
    BREAK_IF_ACTION(FLASH->OPTSR_CUR & FLASH_OPTSR_SWAP_BANK_OPT, err = E_INVALACT);
    BREAK_IF_ACTION(HAL_FLASH_Unlock() != HAL_OK, err = E_HAL);

    for(uint32_t offset = 0u; offset < length; offset += sizeof(word)) {
      memcpy(word, &data[offset], sizeof(word));
      empty = true;
      for(uint32_t i = 0u; i < ITEMSOF(word); i++) {
        if(word[i] != UINT32_MAX) {
          empty = false;
          break;
        }
      }

      if(!empty && HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,
          address + offset, (uint32_t)(uintptr_t)word) != HAL_OK) {
        err = E_HAL;
        break;
      }
    }

    if(HAL_FLASH_Lock() != HAL_OK && err == E_OK) {
      err = E_HAL;
    }

    if(SCB->CCR & SCB_CCR_DC_Msk) {
      CacheInvalidate((const void *)(uintptr_t)address, length);
    }

  } while(0);

  return err;
}

error_t internal_flash_read(uint32_t address, uint8_t *data, uint16_t length)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(data == NULL || !internal_flash_range_valid(address, length), err = E_PARAM);
    BREAK_IF_ACTION(internal_flash_ctx.state != INTERNAL_FLASH_ERASE_IDLE, err = E_BUSY);
    BREAK_IF_ACTION(FLASH->OPTSR_CUR & FLASH_OPTSR_SWAP_BANK_OPT, err = E_INVALACT);

    if(SCB->CCR & SCB_CCR_DC_Msk) {
      CacheInvalidate((const void *)(uintptr_t)address, length);
    }
    memcpy(data, (const void *)(uintptr_t)address, length);

  } while(0);

  return err;
}

void HAL_FLASH_EndOfOperationCallback(uint32_t value)
{
  if(internal_flash_ctx.state != INTERNAL_FLASH_ERASE_IDLE && value == UINT32_MAX) {
    internal_flash_ctx.erase_complete = true;
  }
}

void HAL_FLASH_OperationErrorCallback(uint32_t value)
{
  (void)value;
  if(internal_flash_ctx.state != INTERNAL_FLASH_ERASE_IDLE) {
    internal_flash_ctx.erase_error = true;
  }
}

#endif /* BOOTLOADER */
