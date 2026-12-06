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

void powermoding_switch_shutdown(ecu_powermoding_ctx_t *ctx)
{
  //TODO: IMPLEMENT
}

void powermoding_get_mode_requested(ecu_powermoding_ctx_t *ctx)
{
  ecu_powermoding_request_t mode_requested;

  mode_requested = POWERMODING_REQ_SHUTDOWN;
  for(ecu_powermoding_user_t u = 0; u < POWERMODING_USER_MAX; u++) {
    if(ctx->requests_user[u] < POWERMODING_REQ_MAX && ctx->requests_user[u] > mode_requested) {
      mode_requested = ctx->requests_user[u];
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

INLINE void powermoding_set_state_flag(ecu_powermoding_ctx_t *ctx, ecu_powermoding_state_flag_t mask)
{
  ctx->state_flags |= mask;
}

INLINE void powermoding_clear_state_flag(ecu_powermoding_ctx_t *ctx, ecu_powermoding_state_flag_t mask)
{
  ctx->state_flags &= ~mask;
}

