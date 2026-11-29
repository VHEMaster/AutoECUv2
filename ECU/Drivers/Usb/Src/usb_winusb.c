/*
 * usb_winusb.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "usb.h"
#include "usb_private.h"

bool usb_winusb_is_connected(const usb_ctx_t *ctx)
{
  return ctx != NULL && ctx->configured && !ATOMIC_LOAD(ctx->bus_suspend_pending) && ATOMIC_LOAD(ctx->attached) &&
      ctx->ring_generation == ATOMIC_LOAD(ctx->generation);
}

uint32_t usb_winusb_get_generation(const usb_ctx_t *ctx)
{
  return ctx != NULL ? ATOMIC_LOAD(ctx->generation) : 0u;
}

error_t usb_winusb_tx(usb_ctx_t *ctx, const void *buffer, uint32_t length)
{
  error_t err = E_OK;
  uint32_t used;

  RETURN_IF(ctx == NULL, E_PARAM);
  RETURN_IF(length > 0u && buffer == NULL, E_PARAM);

  do {
    BREAK_IF_ACTION(usb_winusb_is_connected(ctx) == false, err = E_INVALACT);

    used = ctx->tx_write_pointer - ctx->tx_read_pointer;
    if(length > ctx->init.winusb_tx_buffer_size - used) {
      ctx->tx_overflows++;
      err = E_AGAIN;
      break;
    }
    BREAK_IF(length == 0u);

    usb_ring_write(ctx->init.winusb_tx_buffer, ctx->init.winusb_tx_buffer_size, ctx->tx_write_pointer, buffer, length);
    BREAK_IF_ACTION(usb_winusb_is_connected(ctx) == false, err = E_INVALACT);
    ctx->tx_write_pointer += length;

  } while(0);

  return err;
}

error_t usb_winusb_rx(usb_ctx_t *ctx, void *buffer, uint32_t *p_length)
{
  error_t err = E_AGAIN;
  uint32_t length = 0u;

  RETURN_IF(ctx == NULL || p_length == NULL, E_PARAM);
  RETURN_IF(*p_length > 0u && buffer == NULL, E_PARAM);

  do {
    BREAK_IF(usb_winusb_is_connected(ctx) == false);
    length = MIN(ctx->rx_write_pointer - ctx->rx_read_pointer, *p_length);
    BREAK_IF(length == 0u);

    usb_ring_read(ctx->init.winusb_rx_buffer, ctx->init.winusb_rx_buffer_size, ctx->rx_read_pointer, buffer, length);
    BREAK_IF_ACTION(usb_winusb_is_connected(ctx) == false, length = 0u);
    ctx->rx_read_pointer += length;
    err = E_OK;

  } while(0);

  *p_length = length;

  return err;
}

error_t usb_winusb_rx_nocopy(usb_ctx_t *ctx, const void **p_buffer, uint32_t *p_length)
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
    BREAK_IF(usb_winusb_is_connected(ctx) == false);
    position = ctx->rx_read_pointer & (ctx->init.winusb_rx_buffer_size - 1u);
    length = MIN(ctx->rx_write_pointer - ctx->rx_read_pointer, capacity);
    length = MIN(length, ctx->init.winusb_rx_buffer_size - position);
    BREAK_IF(length == 0u);

    *p_buffer = &ctx->init.winusb_rx_buffer[position];
    *p_length = length;

  } while(0);

  return err;
}

error_t usb_winusb_rx_release(usb_ctx_t *ctx, uint32_t length)
{
  error_t err = E_OK;
  uint32_t position;
  uint32_t available;

  RETURN_IF(ctx == NULL, E_PARAM);

  do {
    position = ctx->rx_read_pointer & (ctx->init.winusb_rx_buffer_size - 1u);
    available = MIN(ctx->rx_write_pointer - ctx->rx_read_pointer, ctx->init.winusb_rx_buffer_size - position);
    BREAK_IF_ACTION(length == 0u || length > available, err = E_PARAM);

    ctx->rx_read_pointer += length;

  } while(0);

  return err;
}
