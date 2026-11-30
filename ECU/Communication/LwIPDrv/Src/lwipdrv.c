/*
 * lwipdrv.c
 *
 *  Created on: 17 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "lwipdrv.h"
#include "lwipdrv_private.h"
#include "time.h"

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
#ifndef BOOTLOADER
    tunerstudio_lwip_init(&ctx->tunerstudio, ctx->init.tunerstudio_ctx, &ctx->lwip.ppp_netif);
#endif /* BOOTLOADER */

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

void lwipdrv_loop_main(lwipdrv_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL || !ctx->initialized);
    BREAK_IF(!ATOMIC_TRY_LOCK(ctx->lock));

    lwipdrv_usb_poll(ctx);
    lwipdrv_transport_select(ctx);
    lwipdrv_transport_poll(ctx);
    lwipdrv_ppp_fsm(ctx);
    sys_check_timeouts();
    lwipdrv_transport_switch(ctx);

    lwipdrv_rs422_receive(ctx);
    lwipdrv_winusb_receive(ctx);
    lwipdrv_vcp_receive(ctx);
    lwipdrv_services_poll(ctx);

    ATOMIC_RELEASE(ctx->lock);

  } while(0);
}
