/*
 * powermoding_fsm.c
 *
 *  Created on: Aug 17, 2025
 *      Author: VHEMaster
 */

#include "powermoding_types.h"
#include "powermoding_private.h"
#include "common.h"
#include "ecu_types.h"

static void powermoding_ecu_shutdown_acquire(ecu_powermoding_ctx_t *ctx);
static void powermoding_ecu_shutdown_release(ecu_powermoding_ctx_t *ctx);
static void powermoding_power_shutdown_acquire(ecu_powermoding_ctx_t *ctx);
static void powermoding_power_shutdown_release(ecu_powermoding_ctx_t *ctx);

static void powermoding_ecu_shutdown_acquire(ecu_powermoding_ctx_t *ctx)
{
  error_t err = E_OK;

  (void)err;

  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->shutdown.ecu_acquired == true);
    BREAK_IF(ctx->shutdown.power_acquired == false);

    //TODO: do we need to implement here, or getter is enough?

    ctx->shutdown.ecu_acquired = true;

  } while(0);
}

static void powermoding_ecu_shutdown_release(ecu_powermoding_ctx_t *ctx)
{
  error_t err = E_OK;

  (void)err;

  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->shutdown.ecu_acquired == false);

    //TODO: do we need to implement here, or getter is enough?

    ctx->shutdown.power_acquired = false;
    ctx->shutdown.ecu_acquired = false;

  } while(0);
}


static void powermoding_power_shutdown_acquire(ecu_powermoding_ctx_t *ctx)
{
  error_t err = E_OK;

  (void)err;

  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->shutdown.power_acquired == true);

    //TODO: do we need to implement here, or getter is enough?

    ctx->shutdown.power_acquired = true;

  } while(0);
}

static void powermoding_power_shutdown_release(ecu_powermoding_ctx_t *ctx)
{
  error_t err = E_OK;

  (void)err;

  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->shutdown.power_acquired == false);

    //TODO: do we need to implement here, or getter is enough?

    ctx->shutdown.power_acquired = false;

  } while(0);
}

void powermoding_switch_to_awake(ecu_powermoding_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);
    BREAK_IF(ctx->config == NULL);

    if(ctx->config->shutdown_strategy == POWERMODING_SHUTDOWN_STRATEGY_RELAY_POWEROFF) {
      powermoding_power_shutdown_release(ctx);
      powermoding_ecu_shutdown_release(ctx);
    } else if(ctx->config->shutdown_strategy == POWERMODING_SHUTDOWN_STRATEGY_SLEEP_STANDBY) {
      powermoding_ecu_shutdown_release(ctx);
      powermoding_power_shutdown_acquire(ctx);
    }

  } while(0);
}

void powermoding_switch_to_shutdown(ecu_powermoding_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);
    BREAK_IF(ctx->config == NULL);

    if(ctx->config->shutdown_strategy == POWERMODING_SHUTDOWN_STRATEGY_RELAY_POWEROFF) {
      powermoding_power_shutdown_acquire(ctx);
    } else if(ctx->config->shutdown_strategy == POWERMODING_SHUTDOWN_STRATEGY_SLEEP_STANDBY) {
      powermoding_ecu_shutdown_acquire(ctx);
    }

  } while(0);
}

void powermoding_switch_release(ecu_powermoding_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    powermoding_power_shutdown_release(ctx);
    powermoding_ecu_shutdown_release(ctx);

  } while(0);
}

OPTIMIZE_FAST INLINE
void powermoding_get_mode_requested(ecu_powermoding_ctx_t *ctx)
{
  ecu_powermoding_request_t mode_requested;
  ecu_powermoding_request_t request;

  ctx->request_updated = false;
  mode_requested = POWERMODING_REQ_SHUTDOWN;
  for(ecu_powermoding_user_t u = 0; u < POWERMODING_USER_MAX; u++) {
    if(ctx->config->user_ignore[u] == false) {
      request = ATOMIC_LOAD(ctx->requests_user[u]);
      if(request < POWERMODING_REQ_MAX && request > mode_requested) {
        mode_requested = request;
      }
    }
  }
  ctx->requested = mode_requested;
}

INLINE bool powermoding_get_state_flag(ecu_powermoding_ctx_t *ctx, ecu_powermoding_state_flag_t mask)
{
  bool retval = false;

  if((ctx->state_flags & mask) == mask) {
    retval = true;
  }

  return retval;
}
