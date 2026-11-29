/*
 * lwipdrv.c
 *
 *  Created on: 17 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "lwipdrv.h"
#include "tunerstudio_rs422.h"
#include "tunerstudio_vcp.h"
#include "time.h"
#include "usbd_winusb_requests.h"

#define LWIPDRV_SWITCH_TIMEOUT (500u * TIME_US_IN_MS)

static uint32_t lwipdrv_ppp_output_cb(ppp_pcb *pcb, const void *data, uint32_t len, void *arg)
{
  uint32_t ret = 0u;
  error_t err = E_OK;
  lwipdrv_ctx_t *ctx = arg;

  UNUSED(pcb);

  switch(lwipdrv_arbiter_tx(&ctx->lwip.arbiter)) {
    case LWIPDRV_TRANSPORT_RS422:
      if(ctx->init.rs422_ctx == NULL || ctx->config.rs422_enabled == false ||
          ctx->lwip.rs422_reserved || ctx->lwip.rs422_switch_fsm != LWIPDRV_SWITCH_FSM_IDLE) {
        return 0u;
      }
      err = rs422_tx(ctx->init.rs422_ctx, data, len);
      break;
    case LWIPDRV_TRANSPORT_WINUSB:
      if(ctx->init.usb_ctx == NULL || ctx->config.winusb_enabled == false) {
        return 0u;
      }
      err = usb_winusb_tx(ctx->init.usb_ctx, data, len);
      break;
    case LWIPDRV_TRANSPORT_VCP:
      if(ctx->init.usb_ctx == NULL || ctx->config.vcp_enabled == false ||
          ctx->lwip.vcp_reserved || ctx->lwip.vcp_switch_fsm != LWIPDRV_SWITCH_FSM_IDLE) {
        return 0u;
      }
      err = usb_vcp_tx(ctx->init.usb_ctx, data, len);
      break;
    default:
      return 0u;
  }

  if(err == E_OK) {
    ret = len;
  }

  return ret;
}

static void lwipdrv_ppp_link_cb(ppp_pcb *pcb, int status, void *arg)
{
  lwipdrv_ctx_t *ctx = arg;

  ctx->lwip.link_up = status == PPPERR_NONE;
  if(ctx->lwip.link_up) {
    lwipdrv_arbiter_link_up(&ctx->lwip.arbiter);
  } else {
    lwipdrv_arbiter_close(&ctx->lwip.arbiter);
    if(ctx->configured && ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
      ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_CLOSE;
    }
  }

  (void)pcb;
}

uint32_t sys_now(void)
{
   return HAL_GetTick();
}

uint32_t sys_jiffies(void)
{
   return HAL_GetTick();
}

int rand(void)
{
  static uint32_t state = 0xA341316Cu;

  state ^= state << 13u;
  state ^= state >> 17u;
  state ^= state << 5u;
  state ^= time_now_tick();

  return (int)(state & RAND_MAX);
}

static error_t lwipdrv_init_validate(const lwipdrv_init_ctx_t *init)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(init->rs422_ctx != NULL && init->rs422_instance >= ECU_COMM_RS422_MAX, err = E_PARAM);
    BREAK_IF_ACTION(init->usb_ctx != NULL && init->usb_instance >= ECU_COMM_USB_MAX, err = E_PARAM);
  } while(0);

  return err;
}

error_t lwipdrv_init(lwipdrv_ctx_t *ctx, const lwipdrv_init_ctx_t *init)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init == NULL, err = E_PARAM);
    err = lwipdrv_init_validate(init);
    BREAK_IF(err != E_OK);

    memset(ctx, 0u, sizeof(lwipdrv_ctx_t));
    memcpy(&ctx->init, init, sizeof(lwipdrv_init_ctx_t));

    lwipdrv_arbiter_reset(&ctx->lwip.arbiter);
    if(ctx->init.usb_ctx != NULL) {
      ctx->lwip.winusb_generation = usb_winusb_get_generation(ctx->init.usb_ctx);
      ctx->lwip.vcp_generation = usb_vcp_get_generation(ctx->init.usb_ctx);
    }

    lwip_init();

    ctx->lwip.ppp = pppos_create(&ctx->lwip.ppp_netif,
        lwipdrv_ppp_output_cb, lwipdrv_ppp_link_cb, ctx);
    BREAK_IF_ACTION(ctx->lwip.ppp == NULL, err = E_FAULT);

    doip_lwip_init(&ctx->doip, ctx->init.doip_ctx, &ctx->lwip.ppp_netif);
    tunerstudio_lwip_init(&ctx->tunerstudio, ctx->init.tunerstudio_ctx, &ctx->lwip.ppp_netif);

    ctx->initialized = true;

  } while(0);

  return err;
}

static error_t lwipdrv_config_validate(const lwipdrv_ctx_t *ctx, const lwipdrv_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config->lcp_echo_enabled && config->lcp_echo_interval == 0u, err = E_PARAM);
    BREAK_IF_ACTION(config->rs422_enabled && ctx->init.rs422_ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION((config->winusb_enabled || config->vcp_enabled) && ctx->init.usb_ctx == NULL, err = E_PARAM);
  } while(0);

  return err;
}

error_t lwipdrv_configure(lwipdrv_ctx_t *ctx, const lwipdrv_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = lwipdrv_config_validate(ctx, config);
    BREAK_IF(err != E_OK);

    BREAK_IF_ACTION(!ATOMIC_TRY_LOCK(ctx->lock), err = E_AGAIN);

    memcpy(&ctx->config, config, sizeof(lwipdrv_config_t));
    ctx->configured = ctx->config.enabled;
    ctx->reset_trigger = true;
    ATOMIC_RELEASE(ctx->lock);

  } while(0);

  return err;
}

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

static void lwipdrv_ppp_fsm(lwipdrv_ctx_t *ctx)
{
  if(ctx->reset_trigger) {
    ctx->reset_trigger = false;
    ctx->lwip.ppp_fsm = LWIPDRV_PPP_FSM_CLOSE;
    ctx->lwip.link_up = false;
    lwipdrv_arbiter_close(&ctx->lwip.arbiter);
    doip_lwip_stop(&ctx->doip);
    (void)doip_reset(ctx->init.doip_ctx);
    tunerstudio_lwip_stop(&ctx->tunerstudio);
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

error_t lwipdrv_reset(lwipdrv_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(!ATOMIC_TRY_LOCK(ctx->lock), err = E_AGAIN);

    ctx->reset_trigger = true;
    ATOMIC_RELEASE(ctx->lock);

  } while(0);

  return err;
}

void lwipdrv_loop_slow(lwipdrv_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

  } while(0);
}

void lwipdrv_loop_comm(lwipdrv_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

  } while(0);
}

static void lwipdrv_rs422_select(lwipdrv_ctx_t *ctx)
{
  bool reserved;
  tunerstudio_ctx_t *tunerstudio_ctx = ctx->init.tunerstudio_ctx;

  reserved = tunerstudio_rs422_select(tunerstudio_ctx) && ctx->init.rs422_ctx != NULL &&
      tunerstudio_ctx->init.rs422_ctx == ctx->init.rs422_ctx;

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
  tunerstudio_ctx_t *tunerstudio_ctx = ctx->init.tunerstudio_ctx;

  reserved = tunerstudio_vcp_select(tunerstudio_ctx) && ctx->init.usb_ctx != NULL &&
      tunerstudio_ctx->init.usb_ctx == ctx->init.usb_ctx;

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

void lwipdrv_loop_main(lwipdrv_ctx_t *ctx)
{
  error_t err = E_OK;
  uint32_t bytes;
  const void *buffer;
  uint32_t winusb_generation;
  bool winusb_changed;
  uint32_t vcp_generation;
  bool vcp_changed;
  bool link_up;

  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->initialized == false);
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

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

    lwipdrv_rs422_select(ctx);
    lwipdrv_vcp_select(ctx);
    if((lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_RS422 && ctx->config.rs422_enabled == false) ||
        (lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_WINUSB && ctx->config.winusb_enabled == false) ||
        (lwipdrv_arbiter_tx(&ctx->lwip.arbiter) == LWIPDRV_TRANSPORT_VCP && ctx->config.vcp_enabled == false)) {
      ctx->lwip.no_carrier = true;
      if(ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE) {
        ctx->reset_trigger = true;
      }
    }
    lwipdrv_ppp_fsm(ctx);
    sys_check_timeouts();
    lwipdrv_rs422_switch(ctx);
    lwipdrv_vcp_switch(ctx);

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

    ctx->init.tunerstudio_ctx->rs422.available = ctx->init.tunerstudio_ctx->rs422.requested &&
        (ctx->init.tunerstudio_ctx->init.rs422_ctx != ctx->init.rs422_ctx || ctx->lwip.rs422_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE);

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

    ctx->init.tunerstudio_ctx->vcp.available = ctx->init.tunerstudio_ctx->vcp.requested &&
        (ctx->init.tunerstudio_ctx->init.usb_ctx != ctx->init.usb_ctx || ctx->lwip.vcp_switch_fsm == LWIPDRV_SWITCH_FSM_IDLE);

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

    link_up = ctx->configured && ctx->lwip.link_up &&
        netif_is_link_up(&ctx->lwip.ppp_netif) && ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE;
    doip_lwip_loop(&ctx->doip, link_up);
    tunerstudio_lwip_loop(&ctx->tunerstudio, link_up);
    USBD_WINUSB_SetLinkStatus(ctx->lwip.arbiter.owner, link_up,
        ctx->init.usb_ctx != NULL && ctx->configured && ctx->config.winusb_enabled &&
        ctx->lwip.ppp_fsm == LWIPDRV_PPP_FSM_IDLE && usb_winusb_is_connected(ctx->init.usb_ctx));
    ATOMIC_RELEASE(ctx->lock);

  } while(0);
}
