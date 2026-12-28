/*
 * flash.c
 *
 *  Created on: May 4, 2024
 *      Author: VHEMaster
 */

#include "common.h"
#include "compiler.h"
#include "flash.h"
#include "flash_fsm.h"
#include "flash_memory_layout.h"
#include "powermoding_defines.h"

POWERMODING_FUNCS_DEFINE_CRITICAL(static, POWERMODING_USER_FLASH, 0);

static const ecu_powermoding_cb_funcs_t flash_powermoding_cb_funcs =
    POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_FLASH, 0);

static flash_runtime_ctx_t flash_runtime_ctx = {0};

static BUFFER_DMA ALIGNED_CACHE flash_runtime_dma_ctx_t flash_runtime_dma_ctx = {0};

// Only the owner of flash_lock may select a single copy for a paired update.
void flash_select_copy(flash_copy_t copy, uint32_t generation)
{
  flash_runtime_ctx.copy = copy;
  flash_runtime_ctx.generation = generation;
}

uint32_t flash_read_generation(void)
{
  return flash_runtime_ctx.dma_ctx->section_header.generation;
}

error_t flash_init(void)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    memset(ctx, 0u, sizeof(flash_runtime_ctx_t));
    ctx->dma_ctx = &flash_runtime_dma_ctx;
    ctx->powermoding_funcs = flash_powermoding_cb_funcs;

    err = ecu_devices_get_flash_ctx(ECU_DEVICE_FLASH_1, &ctx->qspi_ctx);
    BREAK_IF(err != E_OK);

    err = flash_mem_layout_init();
    BREAK_IF(err != E_OK);

    ctx->ready = true;

  } while(0);

  return err;
}

void flash_loop_fast(void)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    if(ctx->ready) {
      err = flash_fsm(ctx);
      if(err != E_OK && err != E_AGAIN) {
        //TODO: set error in future
      }
    }
  } while(0);
}

error_t flash_lock(void)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    if(ATOMIC_TRY_LOCK(ctx->locked) == true) {
      if(ctx->powermoding_funcs.request != NULL) {
        err = ctx->powermoding_funcs.request(POWERMODING_REQ_AWAKE);
        BREAK_IF_ACTION(err != E_OK, ATOMIC_RELEASE(ctx->locked));
      }
    } else {
      err = E_AGAIN;
    }

  } while(0);

  return err;
}

error_t flash_unlock(void)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    if(ATOMIC_ISLOCKED(ctx->locked) == false || ctx->cmd_request != FLASH_CMD_NONE) {
      err = E_INVALACT;
    } else {
      if(ctx->powermoding_funcs.reset != NULL) {
        err = ctx->powermoding_funcs.reset();
      }
      flash_select_copy(FLASH_COPY_BOTH, 0);
      ATOMIC_RELEASE(ctx->locked);
    }

  } while(0);

  return err;
}

error_t flash_section_read(uint16_t section_type, uint16_t section_index, flash_payload_version_t *payload_version, void *payload, uint32_t length)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_AGAIN;
  flash_cmd_type_t cmd = FLASH_CMD_READ;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->locked) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_request != FLASH_CMD_NONE && ctx->cmd_request != cmd, err = E_INVALACT);

    if(ctx->cmd_request == FLASH_CMD_NONE) {
      ctx->cmd_section_type = section_type;
      ctx->cmd_section_index = section_index;
      ctx->cmd_payload_version = payload_version != NULL ? *payload_version : 0;
      ctx->cmd_payload_version_p = payload_version;
      ctx->cmd_payload_rx = payload;
      ctx->cmd_length = length;

      ctx->cmd_request = cmd;
      ctx->cmd_errcode = E_AGAIN;
    }
    if(ctx->cmd_errcode != E_AGAIN) {
      err = ctx->cmd_errcode;
      ctx->cmd_request = FLASH_CMD_NONE;
    }

  } while(0);

  return err;
}

error_t flash_section_write(uint16_t section_type, uint16_t section_index, flash_payload_version_t payload_version, const void *payload, uint32_t length)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_AGAIN;
  flash_cmd_type_t cmd = FLASH_CMD_WRITE;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->locked) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_request != FLASH_CMD_NONE && ctx->cmd_request != cmd, err = E_INVALACT);

    if(ctx->cmd_request == FLASH_CMD_NONE) {
      if(ctx->powermoding_funcs.mode_get != NULL) {
        err = ctx->powermoding_funcs.mode_get(&powermode);
        BREAK_IF(err != E_OK);
        BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
      }

      err = E_AGAIN;
      ctx->cmd_section_type = section_type;
      ctx->cmd_section_index = section_index;
      ctx->cmd_payload_version = payload_version;
      ctx->cmd_payload_tx = payload;
      ctx->cmd_length = length;

      ctx->cmd_request = cmd;
      ctx->cmd_errcode = E_AGAIN;
    }
    if(ctx->cmd_errcode != E_AGAIN) {
      err = ctx->cmd_errcode;
      ctx->cmd_request = FLASH_CMD_NONE;
    }

  } while(0);

  return err;
}

error_t flash_mem_base_address(uint32_t *base_address)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(base_address == NULL, err = E_PARAM);

    *base_address = ctx->qspi_ctx->init.memory_base_address;

  } while(0);

  return err;
}

error_t flash_mem_section_address(uint32_t *section_address, uint16_t section_type, uint16_t section_index)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(section_address == NULL, err = E_PARAM);

    err = flash_mem_layout_get_section_address(section_address, section_type, section_index);

  } while(0);

  return err;
}


error_t flash_mem_header_len(uint32_t *header_len)
{
  flash_runtime_ctx_t *ctx = &flash_runtime_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(header_len == NULL, err = E_PARAM);

    *header_len = ECU_FLASH_SECTION_HEADER_LENGTH;

  } while(0);

  return err;
}
