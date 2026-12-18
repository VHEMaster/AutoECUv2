/*
 * config_general_output.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "config_general_output.h"

static const general_output_config_t ecu_modules_general_output_config_default = {
    .enabled = true,
};

error_t ecu_modules_general_output_init(ecu_module_general_output_t instance, general_output_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_GENERAL_OUTPUT_MAX, err = E_PARAM);

    err = general_output_init(ctx);
  } while(0);

  return err;
}

error_t ecu_modules_general_output_get_default_config(ecu_module_general_output_t instance, general_output_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_GENERAL_OUTPUT_MAX || config == NULL, err = E_PARAM);

    *config = ecu_modules_general_output_config_default;
  } while(0);

  return err;
}

error_t ecu_modules_general_output_configure(ecu_module_general_output_t instance, const general_output_config_t *config)
{
  error_t err = E_OK;
  general_output_ctx_t *ctx;

  do {
    err = ecu_modules_get_general_output_ctx(instance, &ctx);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_OUTPUT, instance, false);
    BREAK_IF(err != E_OK);

    err = general_output_configure(ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_OUTPUT, instance, ctx->configured);
  } while(0);

  return err;
}

error_t ecu_modules_general_output_reset(ecu_module_general_output_t instance)
{
  error_t err = E_OK;
  general_output_ctx_t *ctx;

  do {
    err = ecu_modules_get_general_output_ctx(instance, &ctx);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_GENERAL_OUTPUT, instance, false);
    BREAK_IF(err != E_OK);

    err = general_output_reset(ctx);
  } while(0);

  return err;
}
