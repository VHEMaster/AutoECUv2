/*
 * qspi.c
 *
 *  Created on: Apr 25, 2024
 *      Author: VHEMaster
 */

#include "qspi.h"
#include "qspi_fsm.h"
#include "compiler.h"
#include <string.h>

void qspi_loop_fast(qspi_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    err = qspi_fsm(ctx);
    if(err != E_OK && err != E_AGAIN) {
      //TODO: set DTC here?
    }

  } while(0);
}

void qspi_cplt_cb(qspi_ctx_t *ctx)
{
  if(ctx != NULL && ctx->ready == true) {
    ctx->cmd_async_errcode = E_OK;
  }
}

void qspi_err_cb(qspi_ctx_t *ctx)
{
  if(ctx != NULL && ctx->ready == true) {
    ctx->cmd_async_errcode = E_IO;
  }
}

void qspi_timeout_cb(qspi_ctx_t *ctx)
{
  if(ctx != NULL && ctx->ready == true) {
    ctx->cmd_async_errcode = E_TIMEOUT;
  }
}

void qspi_abort_cb(qspi_ctx_t *ctx)
{
  if(ctx != NULL && ctx->ready == true) {
    ctx->cmd_async_errcode = E_ABORTED;
  }
}

error_t qspi_init(qspi_ctx_t *ctx, const qspi_init_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(init_ctx->dma_ctx == NULL, err = E_PARAM);

    memset(ctx, 0, sizeof(qspi_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(qspi_init_t));

    ctx->cmd_poll.Match = 0;
    ctx->cmd_poll.Mask = QSPI_STATUS_REG_BUSY | QSPI_STATUS_REG_WEL;
    ctx->cmd_poll.Mask |= ctx->cmd_poll.Mask << 8;
    ctx->cmd_poll.Interval = QSPI_STATUS_POLL_INTERVAL;
    ctx->cmd_poll.StatusBytesSize = 2;
    ctx->cmd_poll.MatchMode = QSPI_MATCH_MODE_AND;
    ctx->cmd_poll.AutomaticStop = QSPI_AUTOMATIC_STOP_ENABLE;

    ctx->ready = true;

  } while(0);

  return err;
}

error_t qspi_reset(qspi_ctx_t *ctx)
{
  error_t err = E_AGAIN;

  do {
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    if(ctx->init_request == false) {
      memset(&ctx->init.dma_ctx->jedec_quad, 0, sizeof(ctx->init.dma_ctx->jedec_quad));
      memset(&ctx->jedec, 0, sizeof(ctx->jedec));
      ctx->jedec_ready = false;
      ctx->initialized = false;
      ctx->init_request = true;
      ctx->init_errcode = E_AGAIN;
    } else if(ctx->init_errcode != E_AGAIN) {
      ctx->init_request = false;
      err = ctx->init_errcode;
    }

  } while(0);

  return err;
}

error_t qspi_lock(qspi_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false || ctx->initialized == false, err = E_NOTRDY);

    if(ATOMIC_TRY_LOCK(ctx->lock) == true) {
      BREAK_IF_ACTION(ctx->memory_mapping_accept || ctx->memory_mapping_pending,
          err = E_INVALACT; ATOMIC_RELEASE(ctx->lock));
      if(ctx->init.powermoding_funcs.request != NULL) {
        err = ctx->init.powermoding_funcs.request(POWERMODING_REQ_AWAKE);
        BREAK_IF_ACTION(err != E_OK, ATOMIC_RELEASE(ctx->lock));
      }
    } else {
      err = E_AGAIN;
    }

  } while(0);

  return err;
}

error_t qspi_unlock(qspi_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);

    if(ATOMIC_ISLOCKED(ctx->lock) == false || ctx->cmd_ready == true) {
      err = E_INVALACT;
    } else {
      if(ctx->init.powermoding_funcs.reset != NULL) {
        err = ctx->init.powermoding_funcs.reset();
      }
      ATOMIC_RELEASE(ctx->lock);
    }

  } while(0);

  return err;
}

error_t qspi_fast_read(qspi_ctx_t *ctx, uint32_t address, void *payload, uint32_t length)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || payload == NULL || length == 0, err = E_PARAM);
    BREAK_IF_ACTION((address + length > ctx->init.flash_size), err = E_PARAM);
    BREAK_IF_ACTION((length & (ctx->init.flash_dies_count - 1)), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    ctx->cmd_ctx = ctx->init.cmd_hsread;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_ctx.NbData = length;
    ctx->cmd_payload_tx = NULL;
    ctx->cmd_payload_rx = payload;
    ctx->cmd_wren_needed = false;

    ctx->cmd_status_poll_needed = false;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_page_write(qspi_ctx_t *ctx, uint32_t address, const void *payload, uint32_t length)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL || payload == NULL || length == 0, err = E_PARAM);
    BREAK_IF_ACTION(((address & (ctx->init.prog_page_size - 1)) + length > ctx->init.prog_page_size), err = E_PARAM);
    BREAK_IF_ACTION((address + length > ctx->init.flash_size), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_prog;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_ctx.NbData = length;
    ctx->cmd_payload_tx = payload;
    ctx->cmd_payload_rx = NULL;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_delay = ctx->init.delay_program_time;
    ctx->cmd_poll_delay *= length;
    ctx->cmd_poll_delay /= ctx->init.prog_page_size;
    ctx->cmd_poll_timeout = ctx->init.timeout_program_time;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_sector_erase(qspi_ctx_t *ctx, uint32_t address)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION((address > ctx->init.flash_size), err = E_PARAM);
    BREAK_IF_ACTION((address & (ctx->init.erase_sector_size - 1)), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_se;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_delay = ctx->init.delay_sector_erase;
    ctx->cmd_poll_timeout = ctx->init.timeout_sector_erase;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_block_erase(qspi_ctx_t *ctx, uint32_t address)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION((address > ctx->init.flash_size), err = E_PARAM);
    BREAK_IF_ACTION((address & (ctx->init.erase_sector_size - 1)), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_be;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_delay = ctx->init.delay_sector_erase;
    ctx->cmd_poll_timeout = ctx->init.timeout_sector_erase;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_chip_erase(qspi_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_ce;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_delay = ctx->init.delay_chip_erase;
    ctx->cmd_poll_timeout = ctx->init.timeout_chip_erase;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_write_bpr(qspi_ctx_t *ctx, const qspi_bpr_t *bpr)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL || bpr == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_wbpr;
    for(int i = 0; i < QSPI_BPR_SIZE; i++) {
      ctx->bpr.bytes[i] = bpr->bytes[i];
      ctx->init.dma_ctx->payload_bpr[i * 2] = ctx->bpr.bytes[i];
      ctx->init.dma_ctx->payload_bpr[i * 2 + 1] = ctx->bpr.bytes[i];
    }
    ctx->cmd_payload_tx = ctx->init.dma_ctx->payload_bpr;

    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_delay = 0;
    ctx->cmd_poll_timeout = QSPI_BPR_TIMEOUT_US;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}


error_t qspi_otp_read(qspi_ctx_t *ctx, uint32_t address, void *payload, uint32_t length)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || payload == NULL || length == 0, err = E_PARAM);
    BREAK_IF_ACTION((length & (ctx->init.flash_dies_count - 1)), err = E_PARAM);
    BREAK_IF_ACTION((address + length > ctx->init.otp_size), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    ctx->cmd_ctx = ctx->init.cmd_rsid;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_ctx.NbData = length;
    ctx->cmd_payload_tx = NULL;
    ctx->cmd_payload_rx = payload;
    ctx->cmd_wren_needed = false;

    ctx->cmd_status_poll_needed = false;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_otp_write(qspi_ctx_t *ctx, uint32_t address, const void *payload, uint32_t length)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL || payload == NULL || length == 0, err = E_PARAM);
    BREAK_IF_ACTION((length & (ctx->init.flash_dies_count - 1)), err = E_PARAM);
    BREAK_IF_ACTION((address + length > ctx->init.otp_size), err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_psid;
    ctx->cmd_ctx.Address = address;
    ctx->cmd_ctx.NbData = length;
    ctx->cmd_payload_tx = payload;
    ctx->cmd_payload_rx = NULL;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_timeout = ctx->init.timeout_program_time;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_otp_lock(qspi_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t powermode;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&powermode);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(powermode < POWERMODING_MODE_AWAKE, err = E_INVALACT);
    }

    ctx->cmd_ctx = ctx->init.cmd_lsid;
    ctx->cmd_wren_needed = true;

    ctx->cmd_status_poll_needed = true;
    ctx->cmd_poll_timeout = ctx->init.timeout_program_time;

    ctx->cmd_errcode = E_AGAIN;
    ctx->cmd_ready = true;

    err = E_OK;

  } while(0);

  return err;
}

error_t qspi_sync(qspi_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == false, err = E_INVALACT);

    err = ctx->cmd_errcode;
    if(err != E_AGAIN) {
      ctx->cmd_ready = false;
    }

  } while(0);

  return err;
}

error_t qspi_get_jedec(qspi_ctx_t *ctx, qspi_jedec_t *jedec)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || jedec == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ctx->jedec_ready == false, err = E_AGAIN);

    memcpy(jedec, &ctx->jedec, sizeof(qspi_jedec_t));

  } while(0);

  return err;
}

error_t qspi_memory_mapping_set(qspi_ctx_t *ctx, bool enabled)
{
  error_t err = E_AGAIN;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init_errcode != E_OK, err = ctx->init_errcode);
    BREAK_IF_ACTION(ATOMIC_ISLOCKED(ctx->lock) == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->cmd_ready == true, err = E_INVALACT);

    if(ctx->memory_mapping_pending) {
      BREAK_IF_ACTION(ctx->memory_mapping != enabled, err = E_INVALACT);
      err = ctx->cmd_errcode;
      if(err != E_AGAIN) {
        ctx->memory_mapping = ctx->memory_mapping_accept;
        ctx->memory_mapping_pending = false;
      }
    } else if(ctx->memory_mapping_accept == enabled) {
      err = E_OK;
    } else {
      ctx->memory_mapping = enabled;
      ctx->cmd_errcode = E_AGAIN;
      ctx->memory_mapping_pending = true;
    }

  } while(0);

  return err;
}
