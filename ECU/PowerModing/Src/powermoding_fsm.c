/*
 * powermoding_fsm.c
 *
 *  Created on: Aug 17, 2025
 *      Author: VHEMaster
 */

#include "powermoding_types.h"
#include "powermoding_fsm.h"
#include "powermoding_private.h"
#include "common.h"

static void powermoding_fsm_mode_shutdown(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_awake(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_rundown(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_turbotimer(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_inhibited(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_ignition(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_cranking(ecu_powermoding_ctx_t *ctx);
static void powermoding_fsm_mode_running(ecu_powermoding_ctx_t *ctx);

void powermoding_fsm(ecu_powermoding_ctx_t *ctx)
{
  ecu_powermoding_mode_t mode_prev;
  ecu_powermoding_request_t requested_old;
  time_us_t now;
  time_delta_us_t time_delta;
  uint32_t prim;

  powermoding_get_mode_requested(ctx);

  while(true) {
    mode_prev = ctx->mode_current;

    switch(mode_prev) {
      case POWERMODING_MODE_SHUTDOWN:
        powermoding_fsm_mode_shutdown(ctx);
        break;
      case POWERMODING_MODE_AWAKE:
        powermoding_fsm_mode_awake(ctx);
        break;
      case POWERMODING_MODE_IGN_INHIBITED:
        powermoding_fsm_mode_inhibited(ctx);
        break;
      case POWERMODING_MODE_IGN_RUNDOWN:
        powermoding_fsm_mode_rundown(ctx);
        break;
      case POWERMODING_MODE_IGN_TURBOTIMER:
        powermoding_fsm_mode_turbotimer(ctx);
        break;
      case POWERMODING_MODE_IGNITION:
        powermoding_fsm_mode_ignition(ctx);
        break;
      case POWERMODING_MODE_CRANKING:
        powermoding_fsm_mode_cranking(ctx);
        break;
      case POWERMODING_MODE_RUNNING:
        powermoding_fsm_mode_running(ctx);
        break;
      default:
        ctx->mode_current = POWERMODING_MODE_AWAKE;
        ctx->mode_request = POWERMODING_MODE_AWAKE;
        ctx->mode_switch_timestamp = time_now_us();
        break;
    }

    now = time_now_us();
    if(ctx->mode_current >= POWERMODING_MODE_MAX ||
        ctx->mode_request >= POWERMODING_MODE_MAX) {
      ctx->mode_current = POWERMODING_MODE_UNKNOWN;
      ctx->mode_request = POWERMODING_MODE_UNKNOWN;
      ctx->mode_debounce_request = POWERMODING_MODE_UNKNOWN;
    } else if(ctx->mode_current != ctx->mode_request) {
      if(ctx->mode_current == POWERMODING_MODE_SHUTDOWN) {
        powermoding_ecu_shutdown_release(ctx);
      }
      if(ctx->mode_debounce_request != ctx->mode_request) {
        ctx->mode_debounce_timestamp = now;
        ctx->mode_debounce_request = ctx->mode_request;
      }
      time_delta = ctx->config->mode_to_mode_debounce[ctx->mode_current][ctx->mode_request];
      if(time_diff(now, ctx->mode_debounce_timestamp) >= time_delta) {
        prim = EnterCritical();
        if(ctx->request_updated == true) {
          requested_old = ctx->requested;
          powermoding_get_mode_requested(ctx);
          if(ctx->requested != requested_old) {
            ExitCritical(prim);
            continue;
          }
        }
        ctx->mode_current = ctx->mode_request;
        ExitCritical(prim);
      }
    } else {
      ctx->mode_debounce_request = ctx->mode_current;
    }
    break;
  }

  if(ctx->mode_current == POWERMODING_MODE_SHUTDOWN ||
      ctx->mode_current == POWERMODING_MODE_AWAKE) {
    powermoding_power_shutdown_acquire(ctx);
  } else {
    powermoding_power_shutdown_release(ctx);
  }

  if(ctx->mode_current != POWERMODING_MODE_SHUTDOWN) {
    powermoding_ecu_shutdown_release(ctx);
  }

  if(ctx->mode_current != mode_prev) {
    ctx->mode_switch_timestamp = now;
  }
}

static void powermoding_fsm_mode_shutdown(ecu_powermoding_ctx_t *ctx)
{
  time_us_t now, mode_switch_timestamp;
  const ecu_config_powermoding_t *config;

  config = ctx->config;

  mode_switch_timestamp = ctx->mode_switch_timestamp;
  now = time_now_us();

  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
      ctx->mode_request = POWERMODING_MODE_SHUTDOWN;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_AWAKE;
      break;
  }

  if(ctx->mode_request == POWERMODING_MODE_SHUTDOWN) {
    if(time_diff(now, mode_switch_timestamp) > config->shutdown_state_phy_accept_time) {
      powermoding_ecu_shutdown_acquire(ctx);
    }
  } else {
    powermoding_ecu_shutdown_release(ctx);
    ctx->mode_switch_timestamp = now;
  }
}

static void powermoding_fsm_mode_awake(ecu_powermoding_ctx_t *ctx)
{
  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
      ctx->mode_request = POWERMODING_MODE_SHUTDOWN;
      break;
    case POWERMODING_REQ_IGN_INHIBITED:
      ctx->mode_request = POWERMODING_MODE_IGN_INHIBITED;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      ctx->mode_request = POWERMODING_MODE_IGNITION;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_AWAKE;
      break;
  }
}

static void powermoding_fsm_mode_inhibited(ecu_powermoding_ctx_t *ctx)
{
  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
      ctx->mode_request = POWERMODING_MODE_AWAKE;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      ctx->mode_request = POWERMODING_MODE_IGNITION;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_IGN_INHIBITED;
      break;
  }
}

static void powermoding_fsm_mode_rundown(ecu_powermoding_ctx_t *ctx)
{
  bool flag;

  switch(ctx->requested) {
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      ctx->mode_request = POWERMODING_MODE_IGNITION;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
      break;
  }

  if(ctx->mode_request == POWERMODING_MODE_IGN_RUNDOWN) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING) ||
        powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag != true) {
      ctx->mode_request = POWERMODING_MODE_IGN_INHIBITED;
    }
  }
}

static void powermoding_fsm_mode_turbotimer(ecu_powermoding_ctx_t *ctx)
{
  bool flag;

  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
      ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    case POWERMODING_REQ_IGN_TURBOTIMER:
      ctx->mode_request = POWERMODING_MODE_IGN_TURBOTIMER;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      ctx->mode_request = POWERMODING_MODE_IGNITION;
      break;
    default:
      break;
  }

  flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
  if(flag != true) {
    ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
  }
}

static void powermoding_fsm_mode_ignition(ecu_powermoding_ctx_t *ctx)
{
  bool flag;

  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
    case POWERMODING_REQ_IGN_TURBOTIMER:
      ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_IGNITION;
      break;
  }

  if(ctx->mode_request == POWERMODING_MODE_IGNITION) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag == true) {
      ctx->mode_request = POWERMODING_MODE_RUNNING;
    }
  }

  if(ctx->mode_request == POWERMODING_MODE_IGNITION) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
    if(flag == true) {
      ctx->mode_request = POWERMODING_MODE_CRANKING;
    }
  }
}

static void powermoding_fsm_mode_cranking(ecu_powermoding_ctx_t *ctx)
{
  bool flag;

  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
    case POWERMODING_REQ_IGN_TURBOTIMER:
      ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_CRANKING;
      break;
  }

  if(ctx->mode_request == POWERMODING_MODE_CRANKING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag == true) {
      ctx->mode_request = POWERMODING_MODE_RUNNING;
    }
  }

  if(ctx->mode_request == POWERMODING_MODE_CRANKING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
    if(flag != true) {
      ctx->mode_request = POWERMODING_MODE_IGNITION;
    }
  }
}

static void powermoding_fsm_mode_running(ecu_powermoding_ctx_t *ctx)
{
  bool flag;

  switch(ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
      ctx->mode_request = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    case POWERMODING_REQ_IGN_TURBOTIMER:
      ctx->mode_request = POWERMODING_MODE_IGN_TURBOTIMER;
      break;
    default:
      ctx->mode_request = POWERMODING_MODE_RUNNING;
      break;
  }

  if(ctx->mode_request == POWERMODING_MODE_RUNNING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag != true) {
      flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
      if(flag == true) {
        ctx->mode_request = POWERMODING_MODE_CRANKING;
      } else {
        ctx->mode_request = POWERMODING_MODE_IGNITION;
      }
    }
  }
}
