/*
 * lwipdrv_fsm.c
 *
 *      Author: VHEMaster
 */

#include "lwipdrv_private.h"
#include "tunerstudio_rs422.h"
#include "tunerstudio_vcp.h"

#define LWIPDRV_SWITCH_TIMEOUT (500u * TIME_US_IN_MS)

/* Only the lwIP main loop advances the PPP lifecycle. */
static void lwipdrv_ppp_listen_configure(lwipdrv_ctx_t *ctx)
{
  IP4_ADDR(&ctx->lwip.addr_our, ctx->config.ip_addr_our[0], ctx->config.ip_addr_our[1], ctx->config.ip_addr_our[2], ctx->config.ip_addr_our[3]);
  IP4_ADDR(&ctx->lwip.addr_his, ctx->config.ip_addr_his[0], ctx->config.ip_addr_his[1], ctx->config.ip_addr_his[2], ctx->config.ip_addr_his[3]);
  ppp_set_ipcp_ouraddr(ctx->lwip.ppp, &ctx->lwip.addr_our);
  ppp_set_ipcp_hisaddr(ctx->lwip.ppp, &ctx->lwip.addr_his);
  ppp_set_silent(ctx->lwip.ppp, true);

  ctx->lwip.ppp->settings.lcp_echo_interval = ctx->config.lcp_echo_enabled ? ctx->config.lcp_echo_interval : 0u;
  ctx->lwip.ppp->settings.lcp_echo_fails = ctx->config.lcp_echo_fails;
}

void lwipdrv_ppp_fsm(lwipdrv_ctx_t *ctx)
{
  if(ctx->reset_trigger) {
    ctx->reset_trigger = false;
    ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_CLOSE;
    ctx->lwip.link_up = false;
    lwipdrv_arbiter_close(&ctx->lwip.arbiter);
    doip_lwip_stop(&ctx->doip);
    (void)doip_reset(ctx->init.doip_ctx);
#ifndef BOOTLOADER
    tunerstudio_lwip_stop(&ctx->tunerstudio);
#endif /* BOOTLOADER */
  }

  while(true) {
    switch(ctx->lwip.ppp_fsm) {
      case LWIPDRV_PPP_FSM_IDLE:
        break;
      case LWIPDRV_PPP_FSM_CLOSE:
        if(ctx->lwip.ppp->phase != PPP_PHASE_DEAD) {
          ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_WAIT_DEAD;
          (void)ppp_close(ctx->lwip.ppp, ctx->lwip.no_carrier ? 1u : 0u);
          break;
        }
        ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_LISTEN;
        continue;
      case LWIPDRV_PPP_FSM_WAIT_DEAD:
        if(ctx->lwip.ppp->phase == PPP_PHASE_DEAD) {
          ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_LISTEN;
          continue;
        }
        break;
      case LWIPDRV_PPP_FSM_LISTEN:
        ctx->lwip.no_carrier = false;
        lwipdrv_arbiter_reset(&ctx->lwip.arbiter);
        ctx->lwip.link_up = false;
        if(!ctx->configured || (!ctx->config.rs422_enabled && !ctx->config.winusb_enabled && !ctx->config.vcp_enabled)) {
          ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_IDLE;
          break;
        }

        lwipdrv_ppp_listen_configure(ctx);
        if(ppp_listen(ctx->lwip.ppp) == ERR_OK) {
          ppp_set_default(ctx->lwip.ppp);
          ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_IDLE;
        }
        break;
      default:
        ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_CLOSE;
        break;
    }
    break;
  }
}

static void lwipdrv_rs422_select(lwipdrv_ctx_t *ctx)
{
  bool reserved;
#ifdef BOOTLOADER
  reserved = false;
#else
  tunerstudio_ctx_t *tunerstudio_ctx = ctx->init.tunerstudio_ctx;

  reserved = tunerstudio_rs422_select(tunerstudio_ctx) && ctx->init.rs422_ctx != NULL &&
      tunerstudio_ctx->init.rs422_ctx == ctx->init.rs422_ctx;
#endif /* BOOTLOADER */

  if(reserved != ctx->lwip.rs422_reserved) {
    ctx->lwip.rs422_reserved = reserved;
    ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_WAIT_PPP;
    ctx->lwip.rs422_switch_time = time_now_us();

    if(reserved && lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_RS422) {
      ctx->lwip.no_carrier = true;
      ctx->reset_trigger = true;
    }
  }
}

static void lwipdrv_rs422_switch(lwipdrv_ctx_t *ctx)
{
  rs422_ctx_t *rs422_ctx = ctx->init.rs422_ctx;

  if(rs422_ctx == NULL) {
    return;
  }

  while(true) {
    switch(ctx->lwip.rs422_switch_fsm) {
      case LWIPDRV_SWITCH_FSM_IDLE:
        break;
      case LWIPDRV_SWITCH_FSM_WAIT_PPP:
        if(ctx->lwip.rs422_reserved &&
            lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_RS422) {
          break;
        }
        ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_DRAIN_TX;
        continue;
      case LWIPDRV_SWITCH_FSM_DRAIN_TX:
        if(rs422_ctx->configured && (rs422_ctx->tx_busy ||
            ATOMIC_LOAD(rs422_ctx->tx_read_pointer) != ATOMIC_LOAD(rs422_ctx->tx_write_pointer))) {
          if(time_diff(time_now_us(), ctx->lwip.rs422_switch_time) >= LWIPDRV_SWITCH_TIMEOUT) {
            ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_RECOVER;
            continue;
          }
          break;
        }
        ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_DISCARD_RX;
        continue;
      case LWIPDRV_SWITCH_FSM_RECOVER:
        ctx->lwip.rs422_switch_timeouts++;
        ctx->lwip.rs422_switch_time = time_now_us();
        if(rs422_reset(rs422_ctx) == E_OK) {
          ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_DISCARD_RX;
          continue;
        }
        ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_DRAIN_TX;
        break;
      case LWIPDRV_SWITCH_FSM_DISCARD_RX:
        rs422_rx_discard(rs422_ctx);
        ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_IDLE;
        break;
      default:
        ctx->lwip.rs422_switch_fsm = LWIPDRV_SWITCH_FSM_WAIT_PPP;
        break;
    }
    break;
  }
}

static void lwipdrv_vcp_select(lwipdrv_ctx_t *ctx)
{
  bool reserved;
#ifdef BOOTLOADER
  reserved = false;
#else
  tunerstudio_ctx_t *tunerstudio_ctx = ctx->init.tunerstudio_ctx;

  reserved = tunerstudio_vcp_select(tunerstudio_ctx) && ctx->init.usb_ctx != NULL &&
      tunerstudio_ctx->init.usb_ctx == ctx->init.usb_ctx;
#endif /* BOOTLOADER */

  if(reserved != ctx->lwip.vcp_reserved) {
    ctx->lwip.vcp_reserved = reserved;
    ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_WAIT_PPP;
    ctx->lwip.vcp_switch_time = time_now_us();

    if(reserved && lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_VCP) {
      ctx->lwip.no_carrier = true;
      ctx->reset_trigger = true;
    }
  }
}

static void lwipdrv_vcp_switch(lwipdrv_ctx_t *ctx)
{
  usb_ctx_t *usb_ctx = ctx->init.usb_ctx;

  if(usb_ctx == NULL) {
    return;
  }

  while(true) {
    switch(ctx->lwip.vcp_switch_fsm) {
      case LWIPDRV_SWITCH_FSM_IDLE:
        break;
      case LWIPDRV_SWITCH_FSM_WAIT_PPP:
        if(ctx->lwip.vcp_reserved &&
            lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_VCP) {
          break;
        }
        ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_DRAIN_TX;
        continue;
      case LWIPDRV_SWITCH_FSM_DRAIN_TX:
        if(usb_ctx->configured && usb_vcp_is_attached(usb_ctx) && (usb_ctx->vcp.tx_busy ||
            ATOMIC_LOAD(usb_ctx->vcp.tx_read_pointer) != ATOMIC_LOAD(usb_ctx->vcp.tx_write_pointer))) {
          if(time_diff(time_now_us(), ctx->lwip.vcp_switch_time) >= LWIPDRV_SWITCH_TIMEOUT) {
            ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_RECOVER;
            continue;
          }
          break;
        }
        ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_DISCARD_RX;
        continue;
      case LWIPDRV_SWITCH_FSM_RECOVER:
        /* Do not reuse a stalled endpoint before the USB FSM stops it. */
        if(usb_reconnect(usb_ctx) == E_OK) {
          ctx->lwip.vcp_switch_timeouts++;
          ctx->lwip.vcp_switch_time = time_now_us();
        }
        ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_DRAIN_TX;
        break;
      case LWIPDRV_SWITCH_FSM_DISCARD_RX:
        usb_vcp_rx_discard(usb_ctx);
        ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_IDLE;
        break;
      default:
        ctx->lwip.vcp_switch_fsm = LWIPDRV_SWITCH_FSM_WAIT_PPP;
        break;
    }
    break;
  }
}

void lwipdrv_transport_select(lwipdrv_ctx_t *ctx)
{
  lwipdrv_rs422_select(ctx);
  lwipdrv_vcp_select(ctx);
}

void lwipdrv_transport_switch(lwipdrv_ctx_t *ctx)
{
  lwipdrv_rs422_switch(ctx);
  lwipdrv_vcp_switch(ctx);
}
