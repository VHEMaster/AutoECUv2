/*
 * usb_vcp.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "usb.h"
#include "usb_private.h"

bool usb_vcp_is_attached(const usb_ctx_t *ctx)
{
  return ctx != NULL && ATOMIC_LOAD(ctx->vcp.fsm) != USB_VCP_FSM_DETACHED;
}

bool usb_vcp_is_connected(const usb_ctx_t *ctx)
{
  return ctx != NULL && ctx->configured && !ATOMIC_LOAD(ctx->bus_suspend_pending) &&
      usb_vcp_fsm_connected(ctx) &&
      ctx->vcp.ring_generation == ATOMIC_LOAD(ctx->vcp.generation) &&
      ctx->vcp.dtr_ring_generation == ATOMIC_LOAD(ctx->vcp.dtr_generation);
}

uint32_t usb_vcp_get_generation(const usb_ctx_t *ctx)
{
  return ctx != NULL ? ATOMIC_LOAD(ctx->vcp.generation) + ATOMIC_LOAD(ctx->vcp.dtr_generation) : 0u;
}

uint32_t usb_vcp_tx_available(const usb_ctx_t *ctx)
{
  uint32_t used;

  RETURN_IF(usb_vcp_is_connected(ctx) == false, 0u);

  used = ctx->vcp.tx_write_pointer - ctx->vcp.tx_read_pointer;

  return used < ctx->init.vcp_tx_buffer_size ? ctx->init.vcp_tx_buffer_size - used : 0u;
}

error_t usb_vcp_tx(usb_ctx_t *ctx, const void *buffer, uint32_t length)
{
  error_t err = E_OK;
  uint32_t used;

  RETURN_IF(ctx == NULL, E_PARAM);
  RETURN_IF(length > 0u && buffer == NULL, E_PARAM);

  do {
    BREAK_IF_ACTION(usb_vcp_is_connected(ctx) == false, err = E_INVALACT);

    used = ctx->vcp.tx_write_pointer - ctx->vcp.tx_read_pointer;
    if(length > ctx->init.vcp_tx_buffer_size - used) {
      ctx->vcp.tx_overflows++;
      err = E_AGAIN;
      break;
    }
    BREAK_IF(length == 0u);

    usb_ring_write(ctx->init.vcp_tx_buffer, ctx->init.vcp_tx_buffer_size, ctx->vcp.tx_write_pointer, buffer, length);
    BREAK_IF_ACTION(usb_vcp_is_connected(ctx) == false, err = E_INVALACT);
    ctx->vcp.tx_write_pointer += length;

  } while(0);

  return err;
}

error_t usb_vcp_rx(usb_ctx_t *ctx, void *buffer, uint32_t *p_length)
{
  error_t err = E_AGAIN;
  uint32_t length = 0u;

  RETURN_IF(ctx == NULL || p_length == NULL, E_PARAM);
  RETURN_IF(*p_length > 0u && buffer == NULL, E_PARAM);

  do {
    BREAK_IF(usb_vcp_is_connected(ctx) == false);
    length = MIN(ctx->vcp.rx_write_pointer - ctx->vcp.rx_read_pointer, *p_length);
    BREAK_IF(length == 0u);

    usb_ring_read(ctx->init.vcp_rx_buffer, ctx->init.vcp_rx_buffer_size, ctx->vcp.rx_read_pointer, buffer, length);
    BREAK_IF_ACTION(usb_vcp_is_connected(ctx) == false, length = 0u);
    ctx->vcp.rx_read_pointer += length;
    err = E_OK;

  } while(0);

  *p_length = length;

  return err;
}

error_t usb_vcp_rx_nocopy(usb_ctx_t *ctx, const void **p_buffer, uint32_t *p_length)
{
  error_t err = E_OK;
  uint32_t capacity;
  uint32_t position;
  uint32_t length;

  RETURN_IF(ctx == NULL || p_buffer == NULL || p_length == NULL, E_PARAM);

  capacity = *p_length;
  *p_length = 0u;
  *p_buffer = NULL;

  do {
    BREAK_IF(usb_vcp_is_connected(ctx) == false);
    position = ctx->vcp.rx_read_pointer & (ctx->init.vcp_rx_buffer_size - 1u);
    length = MIN(ctx->vcp.rx_write_pointer - ctx->vcp.rx_read_pointer, capacity);
    length = MIN(length, ctx->init.vcp_rx_buffer_size - position);
    BREAK_IF(length == 0u);

    *p_buffer = &ctx->init.vcp_rx_buffer[position];
    *p_length = length;

  } while(0);

  return err;
}

error_t usb_vcp_rx_release(usb_ctx_t *ctx, uint32_t length)
{
  error_t err = E_OK;
  uint32_t position;
  uint32_t available;

  RETURN_IF(ctx == NULL, E_PARAM);

  do {
    BREAK_IF_ACTION(!usb_vcp_is_connected(ctx), err = E_INVALACT);
    position = ctx->vcp.rx_read_pointer & (ctx->init.vcp_rx_buffer_size - 1u);
    available = MIN(ctx->vcp.rx_write_pointer - ctx->vcp.rx_read_pointer, ctx->init.vcp_rx_buffer_size - position);
    BREAK_IF_ACTION(length == 0u || length > available, err = E_PARAM);

    ctx->vcp.rx_read_pointer += length;

  } while(0);

  return err;
}

void usb_vcp_rx_discard(usb_ctx_t *ctx)
{
  uint32_t prim;

  if(ctx != NULL) {
    prim = EnterCritical();
    ctx->vcp.rx_read_pointer = ctx->vcp.rx_write_pointer;
    ExitCritical(prim);
  }
}
