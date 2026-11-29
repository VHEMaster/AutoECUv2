/*
 * usb.c
 *
 *  Created on: 25 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "usb.h"
#include "usb_device.h"
#include "usbd_winusb.h"
#include "usb_private.h"

static bool usb_string_valid(const char *string)
{
  if(string == NULL || *string == '\0') {
    return false;
  }

  for(uint32_t i = 0u; i <= (USBD_MAX_STR_DESC_SIZ - 2u) / 2u; i++) {
    if(string[i] == '\0') {
      return true;
    }
    if((uint8_t)string[i] > 0x7Fu) {
      return false;
    }
  }

  return false;
}

static bool usb_ring_valid(const uint8_t *buffer, uint32_t size, uint32_t packet_size)
{
  return buffer != NULL && size >= packet_size && packet_size != 0u &&
      (size & (size - 1u)) == 0u;
}

static error_t usb_init_validate(const usb_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(init_ctx->vid == 0u || init_ctx->pid_composite == 0u || init_ctx->pid_winusb == 0u || init_ctx->pid_vcp == 0u, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->pid_composite == init_ctx->pid_winusb || init_ctx->pid_composite == init_ctx->pid_vcp ||
        init_ctx->pid_winusb == init_ctx->pid_vcp, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->winusb_rx_packet == NULL || init_ctx->winusb_tx_packet == NULL ||
        init_ctx->vcp_rx_packet == NULL || init_ctx->vcp_tx_packet == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->winusb_rx_packet_size != WINUSB_DATA_FS_MAX_PACKET_SIZE ||
        init_ctx->vcp_rx_packet_size != CDC_DATA_FS_MAX_PACKET_SIZE ||
        init_ctx->winusb_tx_packet_size < WINUSB_DATA_FS_MAX_PACKET_SIZE ||
        init_ctx->vcp_tx_packet_size < CDC_DATA_FS_MAX_PACKET_SIZE ||
        init_ctx->winusb_tx_packet_size > UINT16_MAX || init_ctx->vcp_tx_packet_size > UINT16_MAX, err = E_PARAM);
    BREAK_IF_ACTION(!usb_ring_valid(init_ctx->winusb_rx_buffer, init_ctx->winusb_rx_buffer_size, init_ctx->winusb_rx_packet_size) ||
        !usb_ring_valid(init_ctx->winusb_tx_buffer, init_ctx->winusb_tx_buffer_size, init_ctx->winusb_tx_packet_size) ||
        !usb_ring_valid(init_ctx->vcp_rx_buffer, init_ctx->vcp_rx_buffer_size, init_ctx->vcp_rx_packet_size) ||
        !usb_ring_valid(init_ctx->vcp_tx_buffer, init_ctx->vcp_tx_buffer_size, init_ctx->vcp_tx_packet_size), err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->langid == 0u || !usb_string_valid(init_ctx->manufacturer_string) ||
        !usb_string_valid(init_ctx->product_string) || !usb_string_valid(init_ctx->product_string_winusb) ||
        !usb_string_valid(init_ctx->product_string_vcp) || !usb_string_valid(init_ctx->configuration_string) ||
        !usb_string_valid(init_ctx->interface_string_winusb) || !usb_string_valid(init_ctx->interface_string_vcp), err = E_PARAM);
  } while(0);

  return err;
}

error_t usb_init(usb_ctx_t *ctx, const usb_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);
    err = usb_init_validate(init_ctx);
    BREAK_IF(err != E_OK);

    memset(ctx, 0u, sizeof(usb_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(usb_init_ctx_t));

    usb_set_device_ctx(ctx);

    ctx->initialized = true;

  } while(0);

  return err;
}

error_t usb_configure(usb_ctx_t *ctx, const usb_config_t *config, const uint32_t uid[3])
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->request_reconnect, err = E_AGAIN);
    BREAK_IF_ACTION(config == NULL || uid == NULL, err = E_PARAM);
    BREAK_IF_ACTION(config->enabled && !config->vcp_enabled && !config->winusb_enabled, err = E_PARAM);

    if(ATOMIC_LOAD(ctx->request_init)) {
      err = ATOMIC_LOAD(ctx->request_errcode);
      BREAK_IF(err == E_AGAIN);

      ATOMIC_STORE(ctx->request_init, false);
      BREAK_IF(!ctx->request_reset && usb_config_matches(ctx, config, uid));
      err = E_OK;
    }

    BREAK_IF(ctx->configured && usb_config_matches(ctx, config, uid));

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(usb_config_t));
    }
    if(ctx->uid != uid) {
      memcpy(ctx->uid, uid, sizeof(ctx->uid));
    }

    ctx->request_reset = false;
    ATOMIC_STORE(ctx->request_errcode, E_AGAIN);
    ATOMIC_STORE(ctx->request_init, true);
    err = E_AGAIN;

  } while(0);

  return err;
}

error_t usb_reset(usb_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(ctx->request_reconnect, err = E_AGAIN);

    if(ATOMIC_LOAD(ctx->request_init)) {
      err = ATOMIC_LOAD(ctx->request_errcode);
      BREAK_IF(err == E_AGAIN);

      ATOMIC_STORE(ctx->request_init, false);
      BREAK_IF(ctx->request_reset);
      err = E_OK;
    }

    if(ctx->configured) {
      ctx->request_reset = true;
      ATOMIC_STORE(ctx->request_errcode, E_AGAIN);
      ATOMIC_STORE(ctx->request_init, true);
      err = E_AGAIN;
    }

  } while(0);

  return err;
}

error_t usb_reconnect(usb_ctx_t *ctx)
{
  error_t err = E_OK;
  uint32_t prim;

  RETURN_IF(ctx == NULL || !ctx->initialized, E_PARAM);

  prim = EnterCritical();
  do {
    BREAK_IF_ACTION(!ctx->configured, err = E_INVALACT);
    BREAK_IF_ACTION(ATOMIC_LOAD(ctx->request_init), err = E_AGAIN);

    ctx->request_reconnect = true;
    ctx->request_reset = false;
    ATOMIC_STORE(ctx->request_errcode, E_AGAIN);
    ATOMIC_STORE(ctx->request_init, true);

  } while(0);
  ExitCritical(prim);

  return err;
}

static void usb_lifecycle_loop(usb_ctx_t *ctx)
{
  if(ATOMIC_LOAD(ctx->bus_suspend_pending)) {
    if(usb_reconnect(ctx) == E_OK) {
      ATOMIC_STORE(ctx->bus_suspend_pending, false);
    }
  }
  usb_fsm(ctx);
  if(ctx->request_reconnect && ATOMIC_LOAD(ctx->request_errcode) != E_AGAIN) {
    ATOMIC_STORE(ctx->request_init, false);
    ctx->request_reconnect = false;
  }
}

void usb_loop_main(usb_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL || ctx->initialized == false);

    usb_lifecycle_loop(ctx);
    usb_sync_rings(ctx);
    usb_vcp_loop(ctx, &hUsbDeviceFS);

    BREAK_IF(ctx->configured == false || ctx->config.winusb_enabled == false);

    usb_arm_rx(ctx, &hUsbDeviceFS);
    usb_start_tx(ctx, &hUsbDeviceFS);

  } while(0);
}
