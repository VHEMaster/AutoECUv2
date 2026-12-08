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
  uint32_t prim = EnterCritical();

  powermoding_get_mode_requested(ctx);
  ctx->shutdown_requested = ctx->configured &&
      ctx->mode_current == POWERMODING_MODE_SHUTDOWN &&
      ctx->requested == POWERMODING_REQ_SHUTDOWN;
  if(ctx->shutdown_requested == false) {
    ctx->mode_request = POWERMODING_MODE_AWAKE;
  }

  ExitCritical(prim);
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
