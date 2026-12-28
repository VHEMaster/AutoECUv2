/*
 * config_general_input.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "config_general_input.h"

static const general_input_config_t ecu_modules_general_input_config_default = {
    .enabled = true,
};

error_t ecu_modules_general_input_init(ecu_module_general_input_t instance, general_input_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_GENERAL_INPUT_MAX, err = E_PARAM);

    err = general_input_init(ctx);
  } while(0);

  return err;
}

error_t ecu_modules_general_input_get_default_config(ecu_module_general_input_t instance, general_input_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_GENERAL_INPUT_MAX || config == NULL, err = E_PARAM);

    *config = ecu_modules_general_input_config_default;
    for(uint32_t i = 0; i < GENERAL_INPUT_CHANNELS_MAX; i++) {
      config->channels[i].input_type = ECU_GPIO_INPUT_TYPE_DIGITAL;
    }
  } while(0);

  return err;
}

error_t ecu_modules_general_input_configure(ecu_module_general_input_t instance, const general_input_config_t *config)
{
  error_t err = E_OK;
  general_input_ctx_t *ctx;

  do {
    err = ecu_modules_get_general_input_ctx(instance, &ctx);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_INPUT, instance, false);
    BREAK_IF(err != E_OK);

    err = general_input_configure(ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_INPUT, instance, ctx->configured);
  } while(0);

  return err;
}

error_t ecu_modules_general_input_reset(ecu_module_general_input_t instance)
{
  error_t err = E_OK;
  general_input_ctx_t *ctx;

  do {
    err = ecu_modules_get_general_input_ctx(instance, &ctx);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_INPUT, instance, false);
    BREAK_IF(err != E_OK);

    err = general_input_reset(ctx);
  } while(0);

  return err;
}
