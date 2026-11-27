/*
 * tunerstudio_rs422.c
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#include "tunerstudio_rs422.h"

bool tunerstudio_rs422_select(tunerstudio_ctx_t *ctx)
{
  bool requested = false;
  tunerstudio_rs422_ctx_t *serial;

  do {
    BREAK_IF(ctx == NULL || ctx->initialized == false || ctx->init.rs422_ctx == NULL);

    serial = &ctx->rs422;
    requested = serial->requested;
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

    if(serial->generation != ctx->generation) {
      serial->available = false;
      tunerstudio_arbiter_sync(&ctx->arbiter, ctx->generation);
      serial->error_code = E_OK;
      serial->generation = ctx->generation;
      serial->requested = ctx->configured && ctx->config.rs422_enabled;
      requested = serial->requested;
    }
    ATOMIC_RELEASE(ctx->lock);

  } while(0);

  return requested;
}

static void tunerstudio_rs422_stream_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  rs422_ctx_t *rs422_ctx = ctx->init.rs422_ctx;
  error_t err;
  const uint8_t *tx;
  uint8_t *rx;
  const void *buffer;
  uint16_t capacity;
  uint16_t length;
  uint32_t bytes;

  do {
    err = tunerstudio_arbiter_tx_peek(arbiter, TUNERSTUDIO_TRANSPORT_RS422, &tx, &length);
    if(err == E_OK) {
      err = rs422_tx(rs422_ctx, tx, length);
      BREAK_IF(err == E_AGAIN);
      BREAK_IF_ACTION(err != E_OK, ctx->rs422.error_code = err);

      err = tunerstudio_arbiter_tx_consume(arbiter, TUNERSTUDIO_TRANSPORT_RS422, length);
      BREAK_IF_ACTION(err != E_OK, ctx->rs422.error_code = err);
    }

    err = tunerstudio_arbiter_rx_acquire(arbiter, TUNERSTUDIO_TRANSPORT_RS422, &rx, &capacity);
    BREAK_IF(err != E_OK);

    bytes = capacity;
    err = rs422_rx_nocopy(rs422_ctx, &buffer, &bytes);
    BREAK_IF_ACTION(err != E_OK, ctx->rs422.error_code = err);
    BREAK_IF(bytes == 0u);

    memcpy(rx, buffer, bytes);
    err = rs422_rx_release(rs422_ctx, bytes);
    BREAK_IF_ACTION(err != E_OK, ctx->rs422.error_code = err);

    ctx->rs422.error_code = tunerstudio_arbiter_rx_commit(arbiter, TUNERSTUDIO_TRANSPORT_RS422, bytes);

  } while(0);
}

void tunerstudio_rs422_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_rs422_ctx_t *serial;

  do {
    BREAK_IF(ctx == NULL || ctx->initialized == false || ctx->init.rs422_ctx == NULL);
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

    serial = &ctx->rs422;
    if(serial->generation == ctx->generation && serial->requested) {
      if(serial->available && ctx->init.rs422_ctx->configured) {
        tunerstudio_rs422_stream_loop(ctx);
      } else {
        tunerstudio_arbiter_channel_reset(&ctx->arbiter, TUNERSTUDIO_TRANSPORT_RS422);
      }
    }
    ATOMIC_RELEASE(ctx->lock);

  } while(0);
}
