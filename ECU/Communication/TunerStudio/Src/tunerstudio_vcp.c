/*
 * tunerstudio_vcp.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "tunerstudio_vcp.h"

bool tunerstudio_vcp_select(tunerstudio_ctx_t *ctx)
{
  bool requested = false;
  tunerstudio_vcp_ctx_t *serial;

  do {
    BREAK_IF(ctx == NULL || ctx->initialized == false || ctx->init.usb_ctx == NULL);

    serial = &ctx->vcp;
    requested = serial->requested;
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

    if(serial->generation != ctx->generation) {
      serial->available = false;
      tunerstudio_arbiter_sync(&ctx->arbiter, ctx->generation);
      serial->error_code = E_OK;
      serial->generation = ctx->generation;
      serial->requested = ctx->configured && ctx->config.vcp_enabled;
      requested = serial->requested;
    }
    ATOMIC_RELEASE(ctx->lock);

  } while(0);

  return requested;
}

static void tunerstudio_vcp_stream_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  usb_ctx_t *usb_ctx = ctx->init.usb_ctx;
  error_t err;
  const uint8_t *tx;
  uint8_t *rx;
  const void *buffer;
  uint16_t capacity;
  uint16_t length;
  uint32_t bytes;

  do {
    err = tunerstudio_arbiter_tx_peek(arbiter, TUNERSTUDIO_TRANSPORT_VCP, &tx, &length);
    if(err == E_OK) {
      err = usb_vcp_tx(usb_ctx, tx, length);
      BREAK_IF(err == E_AGAIN);
      BREAK_IF_ACTION(err != E_OK, ctx->vcp.error_code = err);

      err = tunerstudio_arbiter_tx_consume(arbiter, TUNERSTUDIO_TRANSPORT_VCP, length);
      BREAK_IF_ACTION(err != E_OK, ctx->vcp.error_code = err);
    }

    err = tunerstudio_arbiter_rx_acquire(arbiter, TUNERSTUDIO_TRANSPORT_VCP, &rx, &capacity);
    BREAK_IF(err != E_OK);

    bytes = capacity;
    err = usb_vcp_rx_nocopy(usb_ctx, &buffer, &bytes);
    BREAK_IF_ACTION(err != E_OK, ctx->vcp.error_code = err);
    BREAK_IF(bytes == 0u);

    memcpy(rx, buffer, bytes);
    err = usb_vcp_rx_release(usb_ctx, bytes);
    BREAK_IF_ACTION(err != E_OK, ctx->vcp.error_code = err);

    ctx->vcp.error_code = tunerstudio_arbiter_rx_commit(arbiter, TUNERSTUDIO_TRANSPORT_VCP, bytes);

  } while(0);
}

void tunerstudio_vcp_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_vcp_ctx_t *serial;

  do {
    BREAK_IF(ctx == NULL || ctx->initialized == false || ctx->init.usb_ctx == NULL);
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

    serial = &ctx->vcp;
    if(serial->generation == ctx->generation && serial->requested) {
      if(serial->usb_generation != usb_vcp_get_generation(ctx->init.usb_ctx)) {
        serial->usb_generation = usb_vcp_get_generation(ctx->init.usb_ctx);
        tunerstudio_arbiter_channel_reset(&ctx->arbiter, TUNERSTUDIO_TRANSPORT_VCP);
        serial->error_code = E_OK;
      }
      if(serial->available && usb_vcp_is_connected(ctx->init.usb_ctx)) {
        tunerstudio_vcp_stream_loop(ctx);
      } else {
        tunerstudio_arbiter_channel_reset(&ctx->arbiter, TUNERSTUDIO_TRANSPORT_VCP);
      }
    }
    ATOMIC_RELEASE(ctx->lock);

  } while(0);
}
