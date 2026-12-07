/*
 * config_indication.c
 *
 *  Created on: Jun 9, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_indication.h"
#include "config_ignpower.h"
#include "config_extern.h"
#include "compiler.h"

#include "powermoding_defines.h"

typedef struct {
    indication_config_t config_default;
    indication_init_ctx_t init;
    indication_ctx_t *ctx;
}ecu_modules_indication_ctx_t;

static void ecu_modules_indication_ignpower_signal_update_cb(void *usrdata, bool ignpower_active);

static const indication_config_t ecu_modules_indication_config_default = {
    .trigger_source = INDICATION_CONFIG_TRIGGER_CRANKSHAFT,
    .module_ignpower = ECU_MODULE_IGNPOWER_1,
    .ignpower_off_disables = true,

    .ckp_rpm_min = 500.0f,
    .ckp_rpm_max = 10000.0f,

};

POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_1);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_2);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_3);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_4);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_5);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_6);

static RAM_SECTION ecu_modules_indication_ctx_t ecu_modules_indication_ctx[ECU_MODULE_INDICATION_MAX] = {
    [ECU_MODULE_INDICATION_1] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_1),
      },
      .config_default = ecu_modules_indication_config_default,
    },
    [ECU_MODULE_INDICATION_2] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_2),
      },
      .config_default = ecu_modules_indication_config_default,
    },
    [ECU_MODULE_INDICATION_3] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_3),
      },
      .config_default = ecu_modules_indication_config_default,
    },
    [ECU_MODULE_INDICATION_4] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_4),
      },
      .config_default = ecu_modules_indication_config_default,
    },
    [ECU_MODULE_INDICATION_5] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_5),
      },
      .config_default = ecu_modules_indication_config_default,
    },
    [ECU_MODULE_INDICATION_6] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_INDICATIONx, ECU_MODULE_INDICATION_6),
      },
      .config_default = ecu_modules_indication_config_default,
    },
};

static const bool ecu_sensors_indication_enabled_default[ECU_MODULE_INDICATION_MAX] = {
    [ECU_MODULE_INDICATION_1] = true,
    [ECU_MODULE_INDICATION_2] = false,
    [ECU_MODULE_INDICATION_3] = false,
    [ECU_MODULE_INDICATION_4] = false,
    [ECU_MODULE_INDICATION_5] = false,
    [ECU_MODULE_INDICATION_6] = false,
};

static const ecu_gpio_output_pin_t ecu_sensors_indication_output_pin_default[ECU_MODULE_INDICATION_MAX] = {
    [ECU_MODULE_INDICATION_1] = ECU_OUT_PORT1_PIN7,
    [ECU_MODULE_INDICATION_2] = ECU_OUT_NONE,
    [ECU_MODULE_INDICATION_3] = ECU_OUT_NONE,
    [ECU_MODULE_INDICATION_4] = ECU_OUT_NONE,
    [ECU_MODULE_INDICATION_5] = ECU_OUT_NONE,
    [ECU_MODULE_INDICATION_6] = ECU_OUT_NONE,
};

error_t ecu_modules_indication_init(ecu_module_indication_t instance, indication_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX || ctx == NULL, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];
    indication_ctx->ctx = ctx;

    indication_ctx->config_default.enabled = ecu_sensors_indication_enabled_default[instance];
    indication_ctx->config_default.output_pin = ecu_sensors_indication_output_pin_default[instance];

    err = indication_init(indication_ctx->ctx, &indication_ctx->init);
    BREAK_IF(err != E_OK);

    memcpy(&indication_ctx->ctx->config, &indication_ctx->config_default, sizeof(indication_config_t));

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_INDICATION, instance, false);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_indication_get_default_config(ecu_module_indication_t instance, indication_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX || config == NULL, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    memcpy(config, &indication_ctx->config_default, sizeof(indication_config_t));

  } while(0);

  return err;
}

error_t ecu_modules_indication_configure(ecu_module_indication_t instance, const indication_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX || config == NULL, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    if(config->enabled) {
      //err = ecu_modules_ignpower_register_cb(config->module_ignpower, ecu_modules_indication_ignpower_signal_update_cb, indication_ctx);
      //BREAK_IF(err != E_OK);
    }

    err = indication_configure(indication_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_INDICATION, instance, indication_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_indication_reset(ecu_module_indication_t instance)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_reset(indication_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_modules_indication_manual_reset(ecu_module_indication_t instance)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_manual_reset(indication_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_modules_indication_manual_set(ecu_module_indication_t instance, bool manual_enabled)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_manual_set(indication_ctx->ctx, manual_enabled);

  } while(0);

  return err;
}

error_t ecu_modules_indication_force_reset(ecu_module_indication_t instance)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_force_reset(indication_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_modules_indication_force_set(ecu_module_indication_t instance, bool force_enabled)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_force_set(indication_ctx->ctx, force_enabled);

  } while(0);

  return err;
}

error_t ecu_modules_indication_get_data(ecu_module_indication_t instance, indication_data_t *data)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_get_data(indication_ctx->ctx, data);

  } while(0);

  return err;
}

error_t ecu_modules_indication_get_diag(ecu_module_indication_t instance, indication_diag_t *diag)
{
  error_t err = E_OK;
  ecu_modules_indication_ctx_t *indication_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_INDICATION_MAX, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);

    indication_ctx = &ecu_modules_indication_ctx[instance];

    err = indication_get_diag(indication_ctx->ctx, diag);

  } while(0);

  return err;
}
