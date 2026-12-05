/*
 * core_powermoding_fsm.c
 *
 *  Created on: Aug 17, 2025
 *      Author: VHEMaster
 */

#include "core_powermoding_types.h"
#include "core_powermoding_fsm.h"
#include "core_powermoding_private.h"
#include "common.h"

static void powermoding_fsm_mode_shutdown(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_awake(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_rundown(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_turbotimer(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_inhibited(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_ignition(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_cranking(ecu_core_ctx_t *ctx);
static void powermoding_fsm_mode_running(ecu_core_ctx_t *ctx);

void core_powermoding_fsm(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;
  ecu_core_powermoding_mode_t mode_prev;

  pm_ctx = ctx->powermoding;
  mode_prev = pm_ctx->mode_current;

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
      pm_ctx->mode_current = POWERMODING_MODE_SHUTDOWN;
      pm_ctx->mode_switch_timestamp = time_now_us();
      break;
  }

  if(pm_ctx->mode_current != mode_prev) {
    pm_ctx->mode_switch_timestamp = time_now_us();
  }
}

static void powermoding_fsm_mode_shutdown(ecu_core_ctx_t *ctx)
{
  time_us_t now, mode_switch_timestamp;
  ecu_core_powermoding_ctx_t *pm_ctx;
  const ecu_config_powermoding_t *config;

  pm_ctx = ctx->powermoding;
  config = &ctx->calibration->powermoding;

  mode_switch_timestamp = pm_ctx->mode_switch_timestamp;
  now = time_now_us();

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
      pm_ctx->mode_current = POWERMODING_MODE_SHUTDOWN;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_AWAKE;
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_SHUTDOWN) {
    if(time_diff(now, mode_switch_timestamp) > config->standby_state_phy_accept_time) {
      powermoding_switch_shutdown(ctx);
    }
  }
}

static void powermoding_fsm_mode_awake(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
      pm_ctx->mode_current = POWERMODING_MODE_SHUTDOWN;
      break;
    case POWERMODING_REQ_IGN_INHIBITED:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_INHIBITED;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_AWAKE;
      break;
  }
}

static void powermoding_fsm_mode_inhibited(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
      pm_ctx->mode_current = POWERMODING_MODE_AWAKE;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_INHIBITED;
      break;
  }
}

static void powermoding_fsm_mode_rundown(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;
  bool flag;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_IGN_RUNDOWN) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING) ||
        powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag != true) {
      pm_ctx->mode_current = POWERMODING_MODE_IGN_INHIBITED;
    }
  }
}

static void powermoding_fsm_mode_turbotimer(ecu_core_ctx_t *ctx)
{
  time_us_t now, mode_switch_timestamp;
  ecu_core_powermoding_ctx_t *pm_ctx;
  bool flag;

  pm_ctx = ctx->powermoding;

  mode_switch_timestamp = pm_ctx->mode_switch_timestamp;
  now = time_now_us();

  pm_ctx->turbotimer_passed_time = time_diff(now, mode_switch_timestamp);

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
    case POWERMODING_REQ_IGN_TURBOTIMER:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_TURBOTIMER;
      break;
    case POWERMODING_REQ_IGNITION:
    case POWERMODING_REQ_RUNNING:
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      break;
    default:
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_IGN_TURBOTIMER) {
    if(pm_ctx->turbotimer_passed_time > pm_ctx->turbotimer_requested_time) {
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
    }

    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag != true) {
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
    }
  }
}

static void powermoding_fsm_mode_ignition(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;
  bool flag;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
    case POWERMODING_REQ_IGN_TURBOTIMER:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_IGNITION) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag == true) {
      pm_ctx->mode_current = POWERMODING_MODE_RUNNING;
    }
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_IGNITION) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
    if(flag == true) {
      pm_ctx->mode_current = POWERMODING_MODE_CRANKING;
    }
  }
}

static void powermoding_fsm_mode_cranking(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;
  bool flag;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
    case POWERMODING_REQ_IGN_TURBOTIMER:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_CRANKING;
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_CRANKING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag == true) {
      pm_ctx->mode_current = POWERMODING_MODE_RUNNING;
    }
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_CRANKING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
    if(flag != true) {
      pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
    }
  }
}

static void powermoding_fsm_mode_running(ecu_core_ctx_t *ctx)
{
  ecu_core_powermoding_ctx_t *pm_ctx;
  bool flag;

  pm_ctx = ctx->powermoding;

  switch(pm_ctx->requested) {
    case POWERMODING_REQ_SHUTDOWN:
    case POWERMODING_REQ_AWAKE:
    case POWERMODING_REQ_IGN_INHIBITED:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_RUNDOWN;
      break;
    case POWERMODING_REQ_IGN_TURBOTIMER:
      pm_ctx->mode_current = POWERMODING_MODE_IGN_TURBOTIMER;
      break;
    default:
      pm_ctx->mode_current = POWERMODING_MODE_RUNNING;
      break;
  }

  if(pm_ctx->mode_current == POWERMODING_MODE_RUNNING) {
    flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_RUNNING);
    if(flag != true) {
      flag = powermoding_get_state_flag(ctx, POWERMODING_STATE_FLAG_CRANKING);
      if(flag == true) {
        pm_ctx->mode_current = POWERMODING_MODE_CRANKING;
      } else {
        pm_ctx->mode_current = POWERMODING_MODE_IGNITION;
      }
    }
  }
}
