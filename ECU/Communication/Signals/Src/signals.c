/*
 * signals.c
 *
 *  Created on: 13 окт. 2026 г.
 *      Author: VHEMaster
 */

#include "signals.h"
#include "signals_private.h"
#include "config_common.h"

static error_t signals_invalidate_external_parameters(signals_ctx_t *ctx)
{
  error_t err = E_OK;
  signals_runtime_signal_tree_t *signal;
  ecu_core_runtime_value_ctx_t value;
  uint32_t invalid_raw;

  for(uint32_t i = 0; i < ctx->runtime.messages_upstream.signals_used; i++) {
    signal = &ctx->runtime.messages_upstream.signal_tree[i];

    if(signal->signal_config->description.bitlength > 1u) {
      invalid_raw = signals_get_invalid_raw(signal->signal_config);
      value.value = invalid_raw;
    } else {
      value.value = 0u;
    }
    value.valid = false;

    err = ecu_config_common_set_external_parameter(signal->signal_config->parameter_id, &value);
    BREAK_IF(err != E_OK);
  }

  return err;
}

error_t signals_init(signals_ctx_t *ctx, const signals_init_ctx_t *init)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(signals_ctx_t));
    memcpy(&ctx->init, init, sizeof(signals_init_ctx_t));

    ctx->initialized = true;

  } while(0);

  return err;
}

error_t signals_configure(signals_ctx_t *ctx, const signals_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = signals_invalidate_external_parameters(ctx);
    BREAK_IF(err != E_OK);
    ctx->configured = false;
    memcpy(&ctx->config, config, sizeof(signals_config_t));
    memset(&ctx->runtime, 0u, sizeof(signals_runtime_ctx_t));

    if(ctx->config.enabled) {
      err = signals_config_build(ctx);
      BREAK_IF(err != E_OK);
    }

    ctx->configured = ctx->config.enabled;

  } while(0);

  return err;
}

error_t signals_reset(signals_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);

    ctx->reset_trigger = true;

  } while(0);

  return err;
}

void signals_loop_slow(signals_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

  } while(0);
}

void signals_loop_comm(signals_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

    if(ctx->reset_trigger) {
      BREAK_IF(signals_invalidate_external_parameters(ctx) != E_OK);
      memset(ctx, 0u, sizeof(signals_ctx_t));
      return;
    }

    signals_handle_upstream(ctx);
    signals_handle_downstream(ctx);

  } while(0);
}

void signals_loop_main(signals_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

  } while(0);
}

error_t signals_data_write_upstream(signals_ctx_t *ctx, const signals_runtime_messages_fifo_item_t *message)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(message == NULL, err = E_PARAM);

    err = signals_frame_fifo_push(&ctx->runtime.fifo_messages_upstream, message);

  } while(0);

  return err;
}

error_t signals_data_read_downstream(signals_ctx_t *ctx, signals_runtime_messages_fifo_item_t *message)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(message == NULL, err = E_PARAM);

    err = signals_frame_fifo_pull(&ctx->runtime.fifo_messages_downstream, message);

  } while(0);

  return err;
}
