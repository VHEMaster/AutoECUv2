/*
 * config_ignpower.c
 *
 *  Created on: Jun 23, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_ignpower.h"
#include "config_ckp.h"
#include "config_extern.h"
#include "compiler.h"

#include "powermoding_defines.h"

typedef struct {
    ignpower_config_t config_default;
    ignpower_init_ctx_t init;
    ignpower_ctx_t *ctx;
}ecu_modules_ignpower_ctx_t;

static const ignpower_config_t ecu_modules_ignpower_config_default = {
    .input_debounce_off_to_on = 20 * TIME_US_IN_MS,
    .input_debounce_on_to_off = 20 * TIME_US_IN_MS,

    .input_gpio_inverted = false,
    .output_gpio_inverted = false,
};

POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_IGNPOWER, ECU_MODULE_IGNPOWER_1);

static RAM_SECTION ecu_modules_ignpower_ctx_t ecu_modules_ignpower_ctx[ECU_MODULE_IGNPOWER_MAX] = {
    [ECU_MODULE_IGNPOWER_1] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_IGNPOWER, ECU_MODULE_IGNPOWER_1),
      },
      .config_default = ecu_modules_ignpower_config_default,
    },
};

static const bool ecu_modules_ignpower_enabled_default[ECU_MODULE_IGNPOWER_MAX] = {
    [ECU_MODULE_IGNPOWER_1] = true,
};

static const ecu_gpio_input_pin_t ecu_modules_ignpower_input_signal_pin_default[ECU_MODULE_IGNPOWER_MAX] = {
    [ECU_MODULE_IGNPOWER_1] = ECU_IN_PORT2_PIN15,
};

static const ecu_gpio_output_pin_t ecu_modules_ignpower_output_relay_pin_default[ECU_MODULE_IGNPOWER_MAX] = {
    [ECU_MODULE_IGNPOWER_1] = ECU_OUT_PORT1_PIN16,
};

error_t ecu_modules_ignpower_init(ecu_module_ignpower_t instance, ignpower_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX || ctx == NULL, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];
    ignpower_ctx->ctx = ctx;

    ignpower_ctx->config_default.enabled = ecu_modules_ignpower_enabled_default[instance];
    ignpower_ctx->config_default.input_signal_pin = ecu_modules_ignpower_input_signal_pin_default[instance];
    ignpower_ctx->config_default.output_relay_pin = ecu_modules_ignpower_output_relay_pin_default[instance];

    err = ignpower_init(ignpower_ctx->ctx, &ignpower_ctx->init);
    BREAK_IF(err != E_OK);

    memcpy(&ignpower_ctx->ctx->config, &ignpower_ctx->config_default, sizeof(ignpower_config_t));
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_IGNPOWER, instance, false);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_get_default_config(ecu_module_ignpower_t instance, ignpower_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX || config == NULL, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    memcpy(config, &ignpower_ctx->config_default, sizeof(ignpower_config_t));

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_configure(ecu_module_ignpower_t instance, const ignpower_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX || config == NULL, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_configure(ignpower_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_IGNPOWER, instance, ignpower_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_reset(ecu_module_ignpower_t instance)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_reset(ignpower_ctx->ctx);

  } while(0);

  return err;
}
error_t ecu_modules_ignpower_get_data(ecu_module_ignpower_t instance, ignpower_data_t *data)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_get_data(ignpower_ctx->ctx, data);

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_get_diag(ecu_module_ignpower_t instance, ignpower_diag_t *diag)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_get_diag(ignpower_ctx->ctx, diag);

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_shutdown_ready(bool *ready)
{
  error_t err = E_OK;
  ignpower_ctx_t *ctx;
  bool settled = true;

  do {
    BREAK_IF_ACTION(ready == NULL, err = E_PARAM);
    *ready = false;

    for(ecu_module_ignpower_t instance = 0; instance < ECU_MODULE_IGNPOWER_MAX; instance++) {
      ctx = ecu_modules_ignpower_ctx[instance].ctx;
      if(ctx != NULL) {
        err = ignpower_shutdown_ready(ctx, &settled);
        BREAK_IF(err != E_OK);
        BREAK_IF(settled == false);
      }
    }
    BREAK_IF(err != E_OK);

    *ready = settled;

  } while(0);

  return err;
}

void ecu_modules_ignpower_sleep_poll(void)
{
  ignpower_ctx_t *ctx;

  for(ecu_module_ignpower_t instance = 0; instance < ECU_MODULE_IGNPOWER_MAX; instance++) {
    ctx = ecu_modules_ignpower_ctx[instance].ctx;
    if(ctx != NULL) {
      ignpower_loop_slow(ctx);
    }
  }
}

error_t ecu_modules_ignpower_set_input_override(ecu_module_ignpower_t instance, bool valid, bool active)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_set_input_override(ignpower_ctx->ctx, valid, active);

  } while(0);

  return err;
}

error_t ecu_modules_ignpower_set_output_override(ecu_module_ignpower_t instance, bool valid, bool active)
{
  error_t err = E_OK;
  ecu_modules_ignpower_ctx_t *ignpower_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_PARAM);

    ignpower_ctx = &ecu_modules_ignpower_ctx[instance];

    err = ignpower_set_output_override(ignpower_ctx->ctx, valid, active);

  } while(0);

  return err;
}
