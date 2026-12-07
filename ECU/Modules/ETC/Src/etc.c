/*
 * etc.c
 *
 *  Created on: May 16, 2024
 *      Author: VHEMaster
 */

#include "etc.h"
#include "etc_fsm.h"
#include "etc_internal.h"
#include "compiler.h"
#include <string.h>

error_t etc_init(etc_ctx_t *ctx, const etc_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(etc_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(etc_init_ctx_t));

    math_pid_init(&ctx->pid_position);
    math_pid_init(&ctx->pid_speed);

    ctx->ready = true;

  } while(0);

  return err;
}

error_t etc_configure(etc_ctx_t *ctx, const etc_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    BREAK_IF_ACTION(config->spring_below_parking.points_count < 2 ||
        config->spring_below_parking.points_count > ETC_SPRING_POINTS_MAX, err = E_PARAM);
    BREAK_IF_ACTION(config->spring_above_parking.points_count < 2 ||
        config->spring_above_parking.points_count > ETC_SPRING_POINTS_MAX, err = E_PARAM);

    if(ctx->reset_request == false) {
      ctx->configured = false;
      err = etc_powermoding_stop(ctx);
      BREAK_IF(err != E_OK);

      ctx->spring_approach_direction = 0;

      if(&ctx->config != config) {
        memcpy(&ctx->config, config, sizeof(etc_config_t));
      }

      if(ctx->config.enabled == true) {
        err = ecu_config_gpio_input_get_id(ctx->config.power_voltage_pin, &ctx->power_voltage_pin);
        BREAK_IF(err != E_OK);

        err = E_AGAIN;
        ctx->reset_errcode = err;
        ctx->reset_request = true;
      }
    } else if(ctx->reset_errcode != E_AGAIN) {
      err = ctx->reset_errcode;
      ctx->reset_request = false;
      ctx->configured = err == E_OK;
    } else {
      err = E_AGAIN;
    }

  } while(0);

  return err;
}

error_t etc_reset(etc_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;
    err = etc_powermoding_stop(ctx);

  } while(0);

  return err;
}

void etc_loop_slow(etc_ctx_t *ctx)
{
  if(ctx->ready) {
    (void)etc_internal_process(ctx);
  }
}

ITCM_FUNC void etc_loop_fast(etc_ctx_t *ctx)
{
  if(ctx->ready) {
    (void)etc_fsm(ctx);
  }
}

error_t etc_set_enabled(etc_ctx_t *ctx, bool enabled)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->data.enabled = enabled;

  } while(0);

  return err;
}

error_t etc_set_target_position(etc_ctx_t *ctx, float position)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF(ctx->target_allowed == false);

    ctx->data.target_position = position;
    ctx->data.target_by_area = false;

  } while(0);

  return err;
}

error_t etc_set_target_area(etc_ctx_t *ctx, float geometric_area)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF(ctx->target_allowed == false);

    ctx->data.target_area = geometric_area;
    ctx->data.target_by_area = true;

  } while(0);

  return err;
}

error_t etc_get_data(etc_ctx_t *ctx, etc_data_t *data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->configured == false, err = E_NOTRDY);

    *data = ctx->data;

  } while(0);

  return err;
}

error_t etc_get_diag(etc_ctx_t *ctx, etc_diag_t *diag)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->configured == false, err = E_NOTRDY);

    *diag = ctx->diag;

  } while(0);

  return err;
}
