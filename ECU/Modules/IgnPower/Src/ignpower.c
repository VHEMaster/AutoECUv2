/*
 * ignpower.c
 *
 *  Created on: Jun 21, 2024
 *      Author: VHEMaster
 */

#include "ignpower.h"
#include "compiler.h"
#include <string.h>

error_t ignpower_init(ignpower_ctx_t *ctx, const ignpower_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(ignpower_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(ignpower_init_ctx_t));

    ctx->ready = true;

  } while(0);

  return err;
}

error_t ignpower_configure(ignpower_ctx_t *ctx, const ignpower_config_t *config)
{
  error_t err = E_OK;
  time_us_t now;
  bool valid;
  input_value_t input_value;
  bool value_bool;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    if(ctx->configured != false) {
      err = ignpower_reset(ctx);
      BREAK_IF(err != E_OK);
    }

    ctx->configured = false;
    ctx->output_active_prev = false;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(ignpower_config_t));
    }

    if(ctx->config.enabled == true) {
      err = ecu_config_gpio_input_valid(ctx->config.input_signal_pin, &valid);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(valid != true, err = E_PARAM);

      if(valid) {
        err = ecu_config_gpio_input_lock(ctx->config.input_signal_pin);
        BREAK_IF(err != E_OK);
        ctx->input_signal_pin_locked = true;

        err = ecu_config_gpio_input_set_mode(ctx->config.input_signal_pin, ECU_GPIO_INPUT_TYPE_DIGITAL);
        BREAK_IF(err != E_OK);

        err = ecu_config_gpio_input_get_id(ctx->config.input_signal_pin, &ctx->input_signal_pin);
        BREAK_IF(err != E_OK);
      } else {
        ctx->input_signal_pin = ECU_IN_NONE;
      }

      err = ecu_config_gpio_output_valid(ctx->config.output_relay_pin, &valid);
      BREAK_IF(err != E_OK);

      if(valid) {
        err = ecu_config_gpio_output_lock(ctx->config.output_relay_pin);
        BREAK_IF(err != E_OK);
        ctx->output_relay_pin_locked = true;

        err = ecu_config_gpio_output_set_mode(ctx->config.output_relay_pin, ECU_GPIO_TYPE_DIRECT);
        BREAK_IF(err != E_OK);

        err = ecu_config_gpio_output_get_id(ctx->config.output_relay_pin, &ctx->output_relay_pin);
        BREAK_IF(err != E_OK);

        err = ecu_config_gpio_output_write(ctx->config.output_relay_pin, ctx->config.output_gpio_inverted);
        BREAK_IF(err != E_OK);
      } else {
        ctx->output_relay_pin = ECU_OUT_NONE;
      }

      if(ctx->config.standalone_support &&
          ctx->input_signal_pin_locked &&
          ctx->output_relay_pin_locked) {
        err = ecu_config_gpio_input_read(ctx->config.input_signal_pin, &input_value);
        if(err != E_AGAIN) {
          BREAK_IF(err != E_OK);

          value_bool = input_value ? true : false;
          value_bool ^= ctx->config.input_gpio_inverted;
          ctx->data.input_physical = value_bool;
          ctx->data.output_active = value_bool;
          value_bool ^= ctx->config.output_gpio_inverted;

          err = ecu_config_gpio_output_write(ctx->config.output_relay_pin, value_bool);
          BREAK_IF(err != E_OK);

          ctx->output_active_prev = ctx->data.output_active;
        } else {
          err = E_OK;
        }
      }

      now = time_now_us();
      ctx->status_time = now;
      ctx->output_time = now;

      ctx->configured = true;
    }

  } while(0);

  if(err != E_OK) {
    (void)ignpower_reset(ctx);
  }

  return err;
}

error_t ignpower_reset(ignpower_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->configured == false, err = E_NOTRDY);

    if(ctx->init.powermoding_funcs.reset != NULL) {
      err = ctx->init.powermoding_funcs.reset();
      BREAK_IF(err != E_OK);
    }

    if(ctx->input_signal_pin_locked != false) {
      (void)ecu_config_gpio_input_unlock(ctx->config.input_signal_pin);
      ctx->input_signal_pin_locked = false;
    }

    if(ctx->output_relay_pin_locked != false) {
      (void)ecu_config_gpio_output_write(ctx->config.output_relay_pin, ctx->config.output_gpio_inverted);
      (void)ecu_config_gpio_output_unlock(ctx->config.output_relay_pin);
      ctx->output_relay_pin_locked = false;
    }

    ctx->configured = false;

  } while(0);

  return err;
}

void ignpower_loop_slow(ignpower_ctx_t *ctx)
{
  ecu_powermoding_mode_t powermode;
  time_delta_us_t time_debounce;
  input_value_t input_value;
  bool input_bool;
  bool output_bool;
  time_us_t now;
  error_t err;

  if(ctx->ready) {
    if(ctx->configured) {
      now = time_now_us();

      input_bool = ctx->data.input_physical;
      err = input_get_value(ctx->input_signal_pin, &input_value, NULL);
      if(err == E_OK) {
        input_bool = input_value ? true : false;
        input_bool ^= ctx->config.input_gpio_inverted;
      } else if(err != E_AGAIN) {
        ctx->diag.bits.input_signal_error = true;
      }

      if(input_bool != ctx->data.input_physical) {
        if(input_bool) {
          time_debounce = ctx->config.input_debounce_off_to_on;
        } else {
          time_debounce = ctx->config.input_debounce_on_to_off;
        }

        if(time_diff(now, ctx->status_time) >= time_debounce) {
          ctx->data.input_physical = input_bool;
          ctx->status_time = now;
        }
      } else {
        ctx->status_time = now;
      }

      if(ctx->data.input_override_valid) {
        ctx->data.input_active = ctx->data.input_override_value;
      } else {
        ctx->data.input_active = ctx->data.input_physical;
      }

      if(ctx->data.input_active) {
        if(ctx->init.powermoding_funcs.request != NULL) {
          err = ctx->init.powermoding_funcs.request(POWERMODING_REQ_IGNITION);
          if(err != E_OK) {
            ctx->diag.bits.ignpower_handling = true;
          }
        }
      } else {
        if(ctx->init.powermoding_funcs.reset != NULL) {
          err = ctx->init.powermoding_funcs.reset();
          if(err != E_OK) {
            ctx->diag.bits.ignpower_handling = true;
          }
        }
      }

      if(ctx->config.standalone_support) {
        if(ctx->init.powermoding_funcs.mode_get != NULL) {
          err = ctx->init.powermoding_funcs.mode_get(&powermode);
          if(err == E_OK) {
            if(powermode != POWERMODING_MODE_SHUTDOWN) {
              ctx->data.output_active = true;
            } else {
              ctx->data.output_active = false;
            }
          } else {
            ctx->diag.bits.ignpower_handling = true;
          }
        } else {
          ctx->data.output_active = ctx->data.input_active;
        }

        if(ctx->data.output_override_valid) {
          ctx->data.output_active = ctx->data.output_override_value;
        }
      } else {
        if(ctx->data.output_override_valid) {
          ctx->data.output_active = ctx->data.output_override_value;
        } else {
          ctx->data.output_active = false;
        }
      }

      if(ctx->output_active_prev != ctx->data.output_active) {
        if(ctx->output_relay_pin_locked) {
          output_bool = ctx->data.output_active;
          output_bool ^= ctx->config.output_gpio_inverted;
          err = output_set_value(ctx->output_relay_pin, output_bool);
          if(err == E_OK) {
            ctx->output_active_prev = ctx->data.output_active;
          } else {
            ctx->diag.bits.output_relay_error = true;
          }
        } else {
          ctx->output_active_prev = ctx->data.output_active;
        }
      }

    }
  }
}

error_t ignpower_get_data(ignpower_ctx_t *ctx, ignpower_data_t *data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    *data = ctx->data;

  } while(0);

  return err;
}

error_t ignpower_get_diag(ignpower_ctx_t *ctx, ignpower_diag_t *diag)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    *diag = ctx->diag;

  } while(0);

  return err;
}

error_t ignpower_set_input_override(ignpower_ctx_t *ctx, bool valid, bool active)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->data.input_override_valid = valid;
    ctx->data.input_override_value = active;

  } while(0);

  return err;
}

error_t ignpower_set_output_override(ignpower_ctx_t *ctx, bool valid, bool active)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->data.output_override_valid = valid;
    ctx->data.output_override_value = active;

  } while(0);

  return err;
}
