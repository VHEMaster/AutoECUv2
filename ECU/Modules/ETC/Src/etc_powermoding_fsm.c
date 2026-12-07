/*
 * etc_powermoding_fsm.c
 *
 *  Created on: Dec 7, 2026
 *      Author: VHEMaster
 */

#include "etc_fsm.h"
#include "config_motor.h"
#include <math.h>

static error_t etc_powermoding_disable_motor(etc_ctx_t *ctx)
{
  error_t err = ecu_devices_motor_set_enabled(ctx->config.device_motor, false);

  if(err == E_OK) {
    ctx->data.active = false;
  } else if(err != E_AGAIN) {
    ctx->diag.bits.motor_handle_error = true;
  }

  return err;
}

static error_t etc_powermoding_reset_request(etc_ctx_t *ctx)
{
  error_t err = E_OK;

  if(ctx->powermoding_requested) {
    if(ctx->init.powermoding_funcs.reset != NULL) {
      err = ctx->init.powermoding_funcs.reset();
      if(err == E_OK) {
        ctx->powermoding_requested = false;
      }
    } else {
      ctx->powermoding_requested = false;
    }
  }

  return err;
}

error_t etc_powermoding_stop(etc_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    ctx->target_allowed = false;

    if(ctx->powermoding_state != ETC_POWERMODING_FSM_IDLE) {
      err = etc_powermoding_disable_motor(ctx);
      BREAK_IF(err != E_OK);
    }

    err = etc_powermoding_reset_request(ctx);
    BREAK_IF(err != E_OK);

    ctx->powermoding_state = ETC_POWERMODING_FSM_IDLE;

  } while(0);

  return err;
}

static error_t etc_powermoding_parking(etc_ctx_t *ctx, bool position_valid, time_us_t now)
{
  error_t err = E_OK;
  bool in_position = position_valid &&
      fabsf(ctx->tps_data.position - ctx->data.parking_position) <= ctx->config.motor_reach_threshold;

  while(true) {
    switch(ctx->powermoding_state) {
      case ETC_POWERMODING_FSM_IDLE:
      case ETC_POWERMODING_FSM_OPERATING:
        ctx->data.target_position = ctx->data.parking_position;
        ctx->data.target_area = ctx->data.parking_area;
        ctx->data.target_by_area = false;
        if(ctx->data.active == false && in_position) {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING_DISABLE;
        } else {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING;
          ctx->parking_timestamp = now;
          ctx->pos_reach_time = now;
        }
        continue;
      case ETC_POWERMODING_FSM_PARKING:
        if(in_position) {
          ctx->parking_timestamp = now;
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING_WAIT;
        } else if(time_diff(now, ctx->parking_timestamp) >= ctx->config.motor_reach_timeout) {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING_DISABLE;
          continue;
        }
        break;
      case ETC_POWERMODING_FSM_PARKING_WAIT:
        if(in_position == false) {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING;
        } else if(time_diff(now, ctx->parking_timestamp) >= ctx->config.motor_homing_time) {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING_DISABLE;
          continue;
        }
        break;
      case ETC_POWERMODING_FSM_PARKING_DISABLE:
        err = etc_powermoding_disable_motor(ctx);
        if(err == E_OK) {
          err = etc_powermoding_reset_request(ctx);
          if(err == E_OK) {
            ctx->powermoding_state = ETC_POWERMODING_FSM_PARKED;
          }
        }
        break;
      case ETC_POWERMODING_FSM_PARKED:
      default:
        break;
    }
    break;
  }

  return err;
}

error_t etc_powermoding_fsm(etc_ctx_t *ctx, bool position_valid, time_us_t now)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t mode = POWERMODING_MODE_IGNITION;

  do {
    ctx->target_allowed = false;

    if(ctx->data.enabled == false) {
      err = etc_powermoding_stop(ctx);
      break;
    }

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&mode);
      if(err != E_OK) {
        if(ctx->powermoding_state == ETC_POWERMODING_FSM_PARKING_WAIT) {
          ctx->powermoding_state = ETC_POWERMODING_FSM_PARKING;
        }
        break;
      }
    }

    if(mode <= POWERMODING_MODE_AWAKE) {
      err = etc_powermoding_stop(ctx);
      break;
    }

    BREAK_IF(mode == POWERMODING_MODE_IGN_INHIBITED &&
        ctx->powermoding_state == ETC_POWERMODING_FSM_PARKED);

    if(ctx->powermoding_requested == false && ctx->init.powermoding_funcs.request != NULL) {
      err = ctx->init.powermoding_funcs.request(POWERMODING_REQ_IGN_INHIBITED);
      BREAK_IF(err != E_OK);

      ctx->powermoding_requested = true;
    }

    if(mode == POWERMODING_MODE_IGN_INHIBITED) {
      err = etc_powermoding_parking(ctx, position_valid, now);
    } else {
      ctx->powermoding_state = ETC_POWERMODING_FSM_OPERATING;
      ctx->target_allowed = true;
    }

  } while(0);

  return err;
}
