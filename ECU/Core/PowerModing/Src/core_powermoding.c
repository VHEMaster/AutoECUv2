/*
 * core_powermoding.c
 *
 *  Created on: Dec 6, 2026
 *      Author: VHEMaster
 */

#include "core_powermoding.h"
#include "powermoding.h"
#include "common.h"

error_t core_powermoding_init(ecu_core_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);

    err = powermoding_init();
    BREAK_IF(err != E_OK);

    err = powermoding_get_ctx(&ctx->powermoding);
    BREAK_IF(err != E_OK);

    err = powermoding_set_config(&ctx->calibration->powermoding);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

void core_powermoding_loop_slow(ecu_core_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->powermoding == NULL);

    powermoding_loop_slow();

  } while(0);

}
