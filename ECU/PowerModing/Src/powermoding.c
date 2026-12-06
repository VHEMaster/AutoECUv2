/*
 * powermoding.c
 *
 *  Created on: Aug 16, 2025
 *      Author: VHEMaster
 */

#include "powermoding.h"
#include "powermoding_fsm.h"
#include "powermoding_private.h"
#include "common.h"

static ecu_powermoding_ctx_t powermoding_ctx = {0};

error_t powermoding_init(void)
{
  error_t err = E_OK;
  time_us_t now;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    memset(ctx, 0, sizeof(ecu_powermoding_ctx_t));

    now = time_now_us();
    ctx->mode_current = POWERMODING_MODE_UNKNOWN;
    ctx->mode_switch_timestamp = now;
    ctx->turbotimer_passed_time = 0;
    ctx->turbotimer_requested_time = 0;

    ctx->configured = false;

  } while(0);

  return err;
}

error_t powermoding_get_ctx(ecu_powermoding_ctx_t **p_ctx)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(p_ctx == NULL, err = E_PARAM);

    *p_ctx = ctx;

  } while(0);

  return err;
}

error_t powermoding_set_config(const ecu_config_powermoding_t *config)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    ctx->configured = false;

    ctx->config = config;

    ctx->configured = true;

  } while(0);

  return err;
}

void powermoding_loop_slow(void)
{
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF(ctx->configured != true);

    powermoding_get_mode_requested(ctx);

    powermoding_fsm(ctx);

  } while(0);
}

error_t powermoding_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t mode_request)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(mode_request >= POWERMODING_REQ_MAX, err = E_PARAM);

    ctx->requests_user[user] = mode_request;

  } while(0);

  return err;
}

error_t powermoding_get_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t *p_mode_request)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(p_mode_request == NULL, err = E_PARAM);

    *p_mode_request = ctx->requests_user[user];

  } while(0);

  return err;
}

error_t powermoding_user_reset(ecu_powermoding_user_t user)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);

    ctx->requests_user[user] = POWERMODING_REQ_SHUTDOWN;

  } while(0);

  return err;
}

error_t powermoding_mode_get(ecu_powermoding_mode_t *mode)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(mode == NULL, err = E_PARAM);

    *mode = ctx->mode_current;

  } while(0);

  return err;
}

error_t powermoding_turbotimer_set_req_time(time_delta_us_t time)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    ctx->turbotimer_requested_time = time;

  } while(0);

  return err;
}
