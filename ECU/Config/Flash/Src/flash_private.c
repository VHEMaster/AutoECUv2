/*
 * flash_private.c
 *
 *  Created on: 6 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "flash.h"
#include "flash_private.h"

error_t flash_powermoding_hold_acquire(flash_runtime_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->powermoding_funcs.request == NULL, err = E_INVALACT);

    err = ctx->powermoding_funcs.request(POWERMODING_REQ_AWAKE);

  } while(0);

  return err;
}

error_t flash_powermoding_hold_release(flash_runtime_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->powermoding_funcs.reset == NULL, err = E_INVALACT);

    err = ctx->powermoding_funcs.reset();

  } while(0);

  return err;
}
