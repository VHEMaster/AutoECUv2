/*
 * config_general_output.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "config_general_output.h"

static const general_output_config_t ecu_modules_general_output_config_default = {
    .enabled = true,
    .channels = {
        [0] = { // Fuel pump
            .enabled = true,
            .output_pin = ECU_OUT_PORT1_PIN8,
            .source = GENERAL_OUTPUT_SOURCE_POWERMODING,
            .powermoding = {
                .valid_modes = POWERMODING_MODE_MASK_ALL,
                .active_modes = POWERMODING_MODE_MASK_CRANKING | POWERMODING_MODE_MASK_RUNNING |
                    POWERMODING_MODE_MASK_IGN_TURBOTIMER,
                .transitions = {
                    {
                        .initial = true,
                        .from_modes = POWERMODING_MODE_MASK_AWAKE | POWERMODING_MODE_MASK_IGN_INHIBITED |
                            POWERMODING_MODE_MASK_SHUTDOWN,
                        .to_modes = POWERMODING_MODE_MASK_IGNITION,
                        .action = GENERAL_OUTPUT_TRANSITION_FORCE_ON,
                        .duration = 2000 * TIME_US_IN_MS,
                    },
                    {
                        .from_modes = POWERMODING_MODE_MASK_CRANKING | POWERMODING_MODE_MASK_RUNNING |
                            POWERMODING_MODE_MASK_IGN_RUNDOWN,
                        .to_modes = POWERMODING_MODE_MASK_IGNITION,
                        .action = GENERAL_OUTPUT_TRANSITION_HOLD,
                        .duration = 500 * TIME_US_IN_MS,
                    },
                    {
                        .from_modes = POWERMODING_MODE_MASK_CRANKING | POWERMODING_MODE_MASK_RUNNING |
                            POWERMODING_MODE_MASK_IGN_TURBOTIMER,
                        .to_modes = POWERMODING_MODE_MASK_IGN_RUNDOWN,
                        .action = GENERAL_OUTPUT_TRANSITION_HOLD,
                        .duration = 0,
                    },
                    {
                        .from_modes = POWERMODING_MODE_MASK_IGN_RUNDOWN,
                        .to_modes = POWERMODING_MODE_MASK_IGN_INHIBITED | POWERMODING_MODE_MASK_AWAKE,
                        .action = GENERAL_OUTPUT_TRANSITION_HOLD,
                        .duration = 100 * TIME_US_IN_MS,
                    },
                },
            },
            .calcdata = { .threshold_on = 0.5f, .threshold_off = 0.5f },
            .feedback = {
                .source = GENERAL_OUTPUT_FEEDBACK_DISABLED,
                .input_pin = ECU_IN_NONE,
                .input_type = ECU_GPIO_INPUT_TYPE_ANALOG,
                .voltage_threshold_on = 6.0f,
                .voltage_threshold_off = 1.0f,
                .delay_on = 100 * TIME_US_IN_MS,
                .delay_off = 100 * TIME_US_IN_MS,
                .debounce_time_on = 50 * TIME_US_IN_MS,
                .debounce_time_off = 50 * TIME_US_IN_MS,
            },
        },
        [1] = { // Malfunction indicator lamp
            .enabled = true,
            .output_pin = ECU_OUT_PORT1_PIN7,
            .source = GENERAL_OUTPUT_SOURCE_OR,
            .powermoding = {
                .valid_modes = POWERMODING_MODE_MASK_ALL,
                .active_modes = POWERMODING_MODE_MASK_IGNITION | POWERMODING_MODE_MASK_CRANKING,
            },
            .calcdata = { .threshold_on = 0.5f, .threshold_off = 0.5f },
        },
        [2] = { // Starter permission
            .enabled = true,
            .output_pin = ECU_OUT_PORT1_PIN15,
            .source = GENERAL_OUTPUT_SOURCE_POWERMODING,
            .powermoding = {
                .valid_modes = POWERMODING_MODE_MASK_ALL,
                .active_modes = POWERMODING_MODE_MASK_IGNITION | POWERMODING_MODE_MASK_CRANKING,
                .transitions = {
                    {
                        .from_modes = POWERMODING_MODE_MASK_IGNITION | POWERMODING_MODE_MASK_CRANKING,
                        .to_modes = POWERMODING_MODE_MASK_RUNNING,
                        .action = GENERAL_OUTPUT_TRANSITION_HOLD,
                        .duration = 1000 * TIME_US_IN_MS,
                    },
                },
            },
            .calcdata = { .threshold_on = 0.5f, .threshold_off = 0.5f },
        },
        [3] = { // Tachometer, 2 pulses per revolution
            .enabled = true,
            .output_pin = ECU_OUT_PORT1_PIN2,
            .mode = GENERAL_OUTPUT_MODE_FREQUENCY,
            .source = GENERAL_OUTPUT_SOURCE_CALCDATA,
            .frequency = {
                .dutycycle = 0.5f,
                .gain = 2.0f / 60.0f,
                .offset = 0.0f,
            },
        },
        [4] = { // Speedometer, 6000 pulses per km
            .enabled = true,
            .output_pin = ECU_OUT_PORT1_PIN1,
            .mode = GENERAL_OUTPUT_MODE_FREQUENCY,
            .source = GENERAL_OUTPUT_SOURCE_CALCDATA,
            .frequency = {
                .dutycycle = 0.5f,
                .gain = 6000.0f / 3600.0f,
                .offset = 0.0f,
            },
        },
    },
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
