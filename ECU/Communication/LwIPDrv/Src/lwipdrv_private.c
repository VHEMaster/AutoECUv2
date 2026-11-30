/*
 * lwipdrv_private.c
 *
 *      Author: VHEMaster
 */

#include "lwipdrv_private.h"
#include "usbd_winusb_requests.h"

void lwipdrv_usb_poll(lwipdrv_ctx_t *ctx)
{
  uint32_t winusb_generation;
  bool winusb_changed;
  uint32_t vcp_generation;
  bool vcp_changed;

  if(ctx->init.usb_ctx != NULL) {
    winusb_generation = usb_winusb_get_generation(ctx->init.usb_ctx);
    winusb_changed = winusb_generation != ctx->lwip.winusb_generation;
    ctx->lwip.winusb_generation = winusb_generation;
    if(lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_WINUSB &&
        (winusb_changed || usb_winusb_is_connected(ctx->init.usb_ctx) == false)) {
      ctx->lwip.no_carrier = true;
      if(ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
        ctx->reset_trigger = true;
      }
    }

    vcp_generation = usb_vcp_get_generation(ctx->init.usb_ctx);
    vcp_changed = vcp_generation != ctx->lwip.vcp_generation;
    ctx->lwip.vcp_generation = vcp_generation;
    if(lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_VCP &&
        (vcp_changed || usb_vcp_is_connected(ctx->init.usb_ctx) == false)) {
      ctx->lwip.no_carrier = true;
      if(ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
        ctx->reset_trigger = true;
      }
    }

    if((USBD_WINUSB_TakeRequests() & 1u) && ctx->lwip.arbiter.owner == LWIPDRV_TRANSPORT_WINUSB &&
        ctx->lwip.link_up && ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
      ctx->reset_trigger = true;
    }
  }
}

void lwipdrv_transport_poll(lwipdrv_ctx_t *ctx)
{
  if((lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_RS422 && ctx->config.rs422_enabled == false) ||
      (lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_WINUSB && ctx->config.winusb_enabled == false) ||
      (lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_VCP && ctx->config.vcp_enabled == false)) {
    ctx->lwip.no_carrier = true;
    if(ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
      ctx->reset_trigger = true;
    }
  }
}

void lwipdrv_rs422_receive(lwipdrv_ctx_t *ctx)
{
  error_t err;
  uint32_t bytes;
  const void *buffer;

  if(ctx->init.rs422_ctx != NULL && ctx->config.rs422_enabled &&
      ctx->lwip.rs422_reserved == false && ctx->lwip.rs422_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE) {
    bytes = 256u;
    err = rs422_rx_nocopy(ctx->init.rs422_ctx, &buffer, &bytes);
    if(err == E_OK && bytes > 0u) {
      if(ctx->lwip.ppp->phase != PPP_PHASE_DEAD && (ctx->configured || ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_WAIT_DEAD) &&
          lwipdrv_arbiter_rx(&ctx->lwip.arbiter, LWIPDRV_TRANSPORT_RS422)) {
        pppos_input(ctx->lwip.ppp, buffer, bytes);
      }
      (void)rs422_rx_release(ctx->init.rs422_ctx, bytes);
    }
  }

  if(ctx->init.tunerstudio_ctx != NULL) {
    ctx->init.tunerstudio_ctx->rs422.available = ctx->init.tunerstudio_ctx->rs422.requested &&
        (ctx->init.tunerstudio_ctx->init.rs422_ctx != ctx->init.rs422_ctx || ctx->lwip.rs422_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE);
  }
}

void lwipdrv_winusb_receive(lwipdrv_ctx_t *ctx)
{
  error_t err;
  uint32_t bytes;
  const void *buffer;

  if(ctx->init.usb_ctx != NULL && ctx->config.winusb_enabled) {
    bytes = 256u;
    err = usb_winusb_rx_nocopy(ctx->init.usb_ctx, &buffer, &bytes);
    if(err == E_OK && bytes > 0u) {
      if(ctx->lwip.ppp->phase != PPP_PHASE_DEAD && (ctx->configured || ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_WAIT_DEAD) &&
          lwipdrv_arbiter_rx(&ctx->lwip.arbiter, LWIPDRV_TRANSPORT_WINUSB)) {
        pppos_input(ctx->lwip.ppp, buffer, bytes);
      }
      (void)usb_winusb_rx_release(ctx->init.usb_ctx, bytes);
    }
  }
}

void lwipdrv_vcp_receive(lwipdrv_ctx_t *ctx)
{
  error_t err;
  uint32_t bytes;
  const void *buffer;

  if(ctx->init.tunerstudio_ctx != NULL) {
    ctx->init.tunerstudio_ctx->vcp.available = ctx->init.tunerstudio_ctx->vcp.requested &&
        (ctx->init.tunerstudio_ctx->init.usb_ctx != ctx->init.usb_ctx || ctx->lwip.vcp_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE);
  }

  if(ctx->init.usb_ctx != NULL && ctx->config.vcp_enabled &&
      ctx->lwip.vcp_reserved == false && ctx->lwip.vcp_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE) {
    bytes = 256u;
    err = usb_vcp_rx_nocopy(ctx->init.usb_ctx, &buffer, &bytes);
    if(err == E_OK && bytes > 0u) {
      if(ctx->lwip.ppp->phase != PPP_PHASE_DEAD && (ctx->configured || ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_WAIT_DEAD) &&
          lwipdrv_arbiter_rx(&ctx->lwip.arbiter, LWIPDRV_TRANSPORT_VCP)) {
        pppos_input(ctx->lwip.ppp, buffer, bytes);
      }
      (void)usb_vcp_rx_release(ctx->init.usb_ctx, bytes);
    }
  }
}

void lwipdrv_services_poll(lwipdrv_ctx_t *ctx)
{
  bool link_up;

  link_up = ctx->configured && ctx->lwip.link_up &&
      netif_is_link_up(&ctx->lwip.ppp_netif) && ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE;
  doip_lwip_loop(&ctx->doip, link_up);
#ifndef BOOTLOADER
  tunerstudio_lwip_loop(&ctx->tunerstudio, link_up);
#endif /* BOOTLOADER */
  USBD_WINUSB_SetLinkStatus(ctx->lwip.arbiter.owner, link_up,
      ctx->init.usb_ctx != NULL && ctx->configured && ctx->config.winusb_enabled &&
      ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE && usb_winusb_is_connected(ctx->init.usb_ctx));
}

