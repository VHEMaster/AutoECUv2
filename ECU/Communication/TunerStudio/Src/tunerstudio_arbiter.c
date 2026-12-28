/*
 * tunerstudio_arbiter.c
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#include "tunerstudio_protocol.h"

void tunerstudio_arbiter_release(tunerstudio_ctx_t *ctx, tunerstudio_transport_t transport)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;

  if(arbiter->owner == transport) {
    /* An outstanding IPC call still owns the packet until its final poll. */
    arbiter->owner = TUNERSTUDIO_TRANSPORT_NONE;
    arbiter->state = TUNERSTUDIO_ARBITER_IDLE;
    arbiter->length = 0u;
    arbiter->pos = 0u;
    tunerstudio_protocol_reset(&ctx->stream);
  }
}

void tunerstudio_arbiter_sync(tunerstudio_ctx_t *ctx)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;

  if(arbiter->generation != ctx->generation ||
      (arbiter->owner != TUNERSTUDIO_TRANSPORT_NONE &&
       HAL_GetTick() - arbiter->last_activity >= TUNERSTUDIO_SESSION_TIMEOUT_MS)) {
    tunerstudio_arbiter_release(ctx, arbiter->owner);
    arbiter->generation = ctx->generation;
  }
}

bool tunerstudio_arbiter_available(const tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport)
{
  return transport > TUNERSTUDIO_TRANSPORT_NONE && transport < TUNERSTUDIO_TRANSPORT_MAX &&
      (arbiter->owner == TUNERSTUDIO_TRANSPORT_NONE || arbiter->owner == transport);
}

uint32_t tunerstudio_arbiter_input(tunerstudio_ctx_t *ctx, tunerstudio_transport_t transport,
    const void *data, uint32_t bytes)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  uint16_t length;

  RETURN_IF(bytes == 0u || !tunerstudio_arbiter_available(arbiter, transport), 0u);
  RETURN_IF(arbiter->state != TUNERSTUDIO_ARBITER_IDLE || ctx->rpc.state != TUNERSTUDIO_RPC_IDLE, 0u);

  length = tunerstudio_protocol_input(&ctx->stream, arbiter->payload, data, &bytes);
  /* Ignore probe bytes until the parser recognizes a command. */
  if(length != 0u || ctx->stream.received != 0u || ctx->stream.discard != 0u) {
    arbiter->owner = transport;
    arbiter->last_activity = ctx->stream.last_rx;
    if(length != 0u) {
      arbiter->state = TUNERSTUDIO_ARBITER_RX_READY;
    }
  }

  return bytes;
}

error_t tunerstudio_arbiter_tx_peek(tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport,
    const uint8_t **payload, uint16_t *length)
{
  RETURN_IF(arbiter->owner != transport || arbiter->state != TUNERSTUDIO_ARBITER_TX_READY, E_AGAIN);

  *payload = &arbiter->payload[arbiter->pos];
  *length = arbiter->length - arbiter->pos;
  return E_OK;
}

error_t tunerstudio_arbiter_tx_consume(tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport,
    uint16_t length)
{
  RETURN_IF(arbiter->owner != transport || arbiter->state != TUNERSTUDIO_ARBITER_TX_READY, E_AGAIN);
  RETURN_IF(length == 0u || length > arbiter->length - arbiter->pos, E_PARAM);

  arbiter->last_activity = HAL_GetTick();
  arbiter->pos += length;
  if(arbiter->pos == arbiter->length) {
    arbiter->state = TUNERSTUDIO_ARBITER_IDLE;
  }

  return E_OK;
}

void tunerstudio_arbiter_complete(tunerstudio_ctx_t *ctx, error_t err, uint16_t length)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;

  arbiter->error_code = err;
  arbiter->last_activity = HAL_GetTick();
  arbiter->length = err == E_OK ? length : 0u;
  arbiter->pos = 0u;
  arbiter->state = arbiter->length != 0u ? TUNERSTUDIO_ARBITER_TX_READY : TUNERSTUDIO_ARBITER_IDLE;
}
