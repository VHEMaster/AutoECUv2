/*
 * tle4729_fsm.c
 *
 *  Created on: Dec 7, 2026
 *      Author: VHEMaster
 */

#include "tle4729_fsm.h"
#include "compiler.h"

static error_t tle4729_fsm_reset_power_request(tle4729_ctx_t *ctx)
{
  error_t err = E_OK;

  if(ctx->powermoding_requested != false) {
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

static error_t tle4729_fsm_homing(tle4729_ctx_t *ctx)
{
  error_t err = E_OK;
  uint32_t prim;
  int32_t pos_clip;

  switch(ctx->fsm_state) {
    case TLE4729_FSM_IDLE:
    case TLE4729_FSM_OPERATING:
      prim = EnterCritical();
      ctx->pos_target = ctx->config.pos_home;
      if(ctx->config.homing_clips == false) {
        ctx->fsm_state = TLE4729_FSM_HOMING_HOME;
      } else if(ctx->config.homing_additive) {
        ctx->pos_homing_target = 0;
        ctx->fsm_state = TLE4729_FSM_HOMING_ZERO;
      } else {
        pos_clip = ctx->pos_current - ctx->config.homing_steps;
        ctx->pos_homing_target = MAX(pos_clip, INT32_MIN);
        ctx->fsm_state = TLE4729_FSM_HOMING_CLIP;
      }
      ExitCritical(prim);
      break;
    case TLE4729_FSM_HOMING_ZERO:
      if(ctx->moving == false && ctx->pos_current == ctx->pos_homing_target) {
        ctx->pos_homing_target = -ctx->config.homing_steps;
        ctx->fsm_state = TLE4729_FSM_HOMING_CLIP;
      }
      break;
    case TLE4729_FSM_HOMING_CLIP:
      if(ctx->moving == false && ctx->pos_current == ctx->pos_homing_target) {
        prim = EnterCritical();
        ctx->pos_current = 0;
        ctx->fsm_state = TLE4729_FSM_HOMING_HOME;
        ExitCritical(prim);
      }
      break;
    case TLE4729_FSM_HOMING_HOME:
      if(ctx->moving == false && ctx->pos_current == ctx->pos_target) {
        err = tle4729_fsm_reset_power_request(ctx);
        if(err == E_OK) {
          ctx->fsm_state = TLE4729_FSM_PARKED;
        }
      }
      break;
    case TLE4729_FSM_PARKED:
    default:
      break;
  }

  return err;
}

error_t tle4729_fsm(tle4729_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_powermoding_mode_t mode = POWERMODING_MODE_IGNITION;

  do {
    if(ctx->configured == false || ctx->enabled == false) {
      ctx->target_allowed = false;
      ctx->diag_allowed = false;
      ctx->fsm_state = TLE4729_FSM_IDLE;
      err = tle4729_fsm_reset_power_request(ctx);
      break;
    }

    if(ctx->init.powermoding_funcs.mode_get != NULL) {
      err = ctx->init.powermoding_funcs.mode_get(&mode);
      BREAK_IF(err != E_OK);
    }

    if(mode <= POWERMODING_MODE_AWAKE) {
      ctx->diag_allowed = false;
      ctx->target_allowed = false;
      ctx->fsm_state = TLE4729_FSM_IDLE;
      err = tle4729_fsm_reset_power_request(ctx);
      break;
    } else {
      ctx->diag_allowed = true;
    }

    if(mode == POWERMODING_MODE_IGN_INHIBITED) {
      ctx->target_allowed = false;
      BREAK_IF(ctx->fsm_state == TLE4729_FSM_PARKED);
    }

    if(ctx->powermoding_requested == false) {
      if(ctx->init.powermoding_funcs.request != NULL) {
        err = ctx->init.powermoding_funcs.request(POWERMODING_REQ_IGN_INHIBITED);
        BREAK_IF(err != E_OK);
      }
      ctx->powermoding_requested = true;
    }

    if(mode == POWERMODING_MODE_IGN_INHIBITED) {
      err = tle4729_fsm_homing(ctx);
    } else {
      ctx->fsm_state = TLE4729_FSM_OPERATING;
      ctx->target_allowed = true;
    }

  } while(0);

  return err;
}
