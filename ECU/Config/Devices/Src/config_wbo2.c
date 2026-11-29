/*
 * config_wbo2.c
 *
 *  Created on: Apr 9, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_rcc.h"
#include "config_wbo2.h"
#include "config_loop.h"
#include "config_gpio.h"
#include "config_extern.h"
#include "middlelayer_spi.h"
#include "compiler.h"

#define ECU_WBO2_VOLTAGE_UPDATE_PERIOD    (1500)

typedef struct {
    ecu_spi_slave_enum_t slave_index;
    cj125_init_ctx_t init;
    cj125_config_t config_default;
    cj125_heater_t heater;
    cj125_ctx_t *ctx;
    ecu_gpio_input_pin_t input_ua;
    ecu_gpio_input_pin_t input_ur;
    ecu_gpio_input_pin_t input_ref;
    ecu_gpio_input_pin_t input_pwr;

    input_id_t input_id_ua;
    input_id_t input_id_ur;
    input_id_t input_id_ref;
    input_id_t input_id_pwr;

}ecu_devices_wbo2_ctx_t;

static const cj125_config_t ecu_devices_wbo2_config_default = {
    .res_to_temp_relation = {
        .input = { 60.0f, 70.0f, 80.0f, 90.0f, 100.0f, 200.0f, 300.0f, 400.0f, 500.0f, 600.0f, 700.0f, 800.0f, 900.0f, 1000.0f, 1500.0f },
        .output = { 1176.0f, 1108.0f, 1056.0f, 1021.0f, 991.0f, 845.0f, 780.0f, 740.0f, 711.0f, 689.0f, 672.0f, 656.0f, 643.0f, 633.0f, 0.0f },
        .items = 14,
    },
    // LSU 4.9
    .curr_to_lambda_relation = {
        .input = { -2.000f, -1.602f, -1.243f, -0.927f, -0.800, -0.652f, -0.405, -0.183f, -0.106f, -0.040f, 0.000f, 0.015f, 0.097f, 0.193f, 0.250f, 0.329f, 0.671f, 0.938f, 1.150f, 1.385f, 1.700f, 2.000f, 2.150f, 2.250f },
        .output = {  0.650f, 0.700f, 0.750f, 0.800f, 0.822f, 0.850f, 0.900f, 0.950f, 0.970f, 0.990f, 1.003f, 1.010f, 1.050f, 1.100f, 1.132f, 1.179f, 1.429f, 1.701f, 1.990f, 2.434f, 3.413f, 5.391f, 7.506f, 10.119f },
        .items = 24,
    },
    /*
    // LSU ADV
    .curr_to_lambda_relation = {
        .input = { -1.38f, -1.11f, -0.88f, -0.65f, -0.475f, -0.37f, -0.30f, -0.16f, -0.076f, -0.048f, -0.020f, 0.01167f, 0.03278f, 0.06444f, 0.08556f, 0.17f, 0.2308f, 0.36f, 0.40148f, 0.52f, 0.5474f, 0.77f, 1.4f },
        .output = { 0.65f, 0.70f, 0.75f, 0.80f, 0.85f, 0.88f, 0.90f, 0.95f, 0.98f, 0.99f, 1.00f, 1.03f, 1.05f, 1.08f, 1.10f, 1.18f, 1.26f, 1.43f, 1.50f, 1.70f, 1.78f, 2.43f, 5.00f },
        .items = 23,
    },
    */

    .staged_nunited = CJ125_CONFIG_STAGED_STAGED,
    .config_staged = {
        [CJ125_CONFIG_STAGED_STAGE_IDLE] = {
            .reg_enscun = true,
            .reg_set_dia_q = false,
            .pa_enabled = false,
            .pump_ref_current = CJ125_CONFIG_PRC_OFF,
        },
        [CJ125_CONFIG_STAGED_STAGE_PREHEAT] = {
            .reg_enscun = true,
            .reg_set_dia_q = false,
            .pa_enabled = false,
            .pump_ref_current = CJ125_CONFIG_PRC_OFF,
        },
        [CJ125_CONFIG_STAGED_STAGE_HEATUP_INITIAL] = {
            .reg_enscun = false,
            .reg_set_dia_q = false,
            .pa_enabled = false,
            .pump_ref_current = CJ125_CONFIG_PRC_OFF,
        },
        [CJ125_CONFIG_STAGED_STAGE_HEATUP_FINAL] = {
            .reg_enscun = false,
            .reg_set_dia_q = false,
            .pa_enabled = false,
            .pump_ref_current = CJ125_CONFIG_PRC_20UA,
        },
        [CJ125_CONFIG_STAGED_STAGE_OPERATING] = {
            .reg_enscun = false,
            .reg_set_dia_q = false,
            .pa_enabled = true,
            .pump_ref_current = CJ125_CONFIG_PRC_20UA,
        },
    },
    .config_united = {
        .reg_enscun = false,
        .reg_set_dia_q = false,
        .pa_enabled = true,
        .pump_ref_current = CJ125_CONFIG_PRC_20UA,
    },

    .heated_value_thr_source = CJ125_CONFIG_HEATED_TEMP_THR_SRC_RESISTANCE,
    .heated_value_thr_override = false,

    .heatup_ref_resistance_initial = 1000.0f,
    .heatup_ref_temperature_initial = 630.0f,

    .heatup_ref_resistance_cplt = 300.0f,
    .heatup_ref_temperature_cplt = 780.0f,

    .calibration_ref_resistance = 300.0f,
    .calibration_ref_res_max_deviation = 50.0f,

    .shunt_resistance = 62.0f,
    .pushpull_resistance = 47000.0f,
    .ampfactor = CJ125_AF_17,

    // LSU ADV: disable or change to 1% per 100°C
    .lambda_temperature_correction = false,
    .temperature_correction_value = 0.0004f,
    .temperature_correction_reference = 780.0f,

    .heater_preheat_voltage = 2.0f,
    .heater_initial_voltage = 5.0f,
    .heater_initial_max_voltage = 11.0f,
    .heater_max_voltage = 12.0f,
    .heater_ramp_rate = 0.3f,
    .heater_nominal_voltage = 7.5f,
    .heater_temperature_timeout = 10 * TIME_US_IN_S,
    .heater_pid_update_period = 5 * TIME_US_IN_MS,
    .heater_pid_koffs = {
        .Kp = 0.1f,
        .Ki = 0.01f,
        .Kd = 0.0001f,
    },
};

static const bool ecu_devices_wbo2_enabled_default[ECU_DEVICE_WBO2_MAX] = {
    [ECU_DEVICE_WBO2_1] = true,
    [ECU_DEVICE_WBO2_2] = true,
};

static RAM_SECTION ecu_devices_wbo2_ctx_t ecu_devices_wbo2_ctx[ECU_DEVICE_WBO2_MAX] = {
    [ECU_DEVICE_WBO2_1] = {
      .slave_index = ECU_SPI_SLAVE_WBO21,
      .init = {
          .nrst_pin = { .port = LAMBDA_NRST_GPIO_Port, .pin = LAMBDA_NRST_Pin },
      },
      .config_default = ecu_devices_wbo2_config_default,
      .heater = {
          .heater_pwm = &htim15,
          .heater_pwm_ch = TIM_CHANNEL_1,
          .heater_nen_pin = { .port = LAMBDA_HEATER_NEN_GPIO_Port, .pin = LAMBDA_HEATER_NEN_Pin },
      },
      .input_ua = ECU_IN_PORT2_PIN5,
      .input_ur = ECU_IN_PORT2_PIN6,
      .input_ref = ECU_IN_PORT2_V5V,
      .input_pwr = ECU_IN_PORT2_VIGN,
    },
    [ECU_DEVICE_WBO2_2] = {
      .slave_index = ECU_SPI_SLAVE_WBO22,
      .init = {
          .nrst_pin = { .port = LAMBDA_NRST_GPIO_Port, .pin = LAMBDA_NRST_Pin },
      },
      .config_default = ecu_devices_wbo2_config_default,
      .heater = {
          .heater_pwm = &htim15,
          .heater_pwm_ch = TIM_CHANNEL_2,
          .heater_nen_pin = { .port = LAMBDA_HEATER_NEN_GPIO_Port, .pin = LAMBDA_HEATER_NEN_Pin },
      },
      .input_ua = ECU_IN_PORT2_PIN7,
      .input_ur = ECU_IN_PORT2_PIN8,
      .input_ref = ECU_IN_PORT2_V5V,
      .input_pwr = ECU_IN_PORT2_VIGN,
    },
};

static void ecu_devices_wbo2_update_voltages_cb(ecu_devices_wbo2_ctx_t *wbo2_ctx)
{
  error_t err = E_OK;
  cj125_voltages_t voltages;
  input_value_t value;

  do {
    err = input_get_value(wbo2_ctx->input_id_ua, &value, NULL);
    BREAK_IF(err != E_OK);
    voltages.ua = (float)value * INPUTS_ANALOG_MULTIPLIER_R;

    err = input_get_value(wbo2_ctx->input_id_ur, &value, NULL);
    BREAK_IF(err != E_OK);
    voltages.ur = (float)value * INPUTS_ANALOG_MULTIPLIER_R;

    err = input_get_value(wbo2_ctx->input_id_ref, &value, NULL);
    BREAK_IF(err != E_OK);
    voltages.ref = (float)value * INPUTS_ANALOG_MULTIPLIER_R;

    err = input_get_value(wbo2_ctx->input_id_pwr, &value, NULL);
    BREAK_IF(err != E_OK);
    voltages.pwr = (float)value * INPUTS_ANALOG_MULTIPLIER_R;

    err = cj125_update_voltages(wbo2_ctx->ctx, &voltages);
    BREAK_IF(err != E_OK);

  } while(0);

  if(err != E_OK && err != E_AGAIN) {
    //TODO: set DTC here
  }
}


error_t ecu_devices_wbo2_init(ecu_device_wbo2_t instance, cj125_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX || ctx == NULL, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];
    wbo2_ctx->ctx = ctx;
    wbo2_ctx->config_default.enabled = ecu_devices_wbo2_enabled_default[instance];

    err = middlelayer_spi_get_slave(&wbo2_ctx->init.spi_slave, wbo2_ctx->slave_index);
    BREAK_IF(err != E_OK);

    err = cj125_init(wbo2_ctx->ctx, &wbo2_ctx->init);
    BREAK_IF(err != E_OK);

    memcpy(&wbo2_ctx->ctx->config, &wbo2_ctx->config_default, sizeof(cj125_config_t));

    err = ecu_config_get_tim_base_frequency(wbo2_ctx->heater.heater_pwm, &wbo2_ctx->heater.tim_base_freq);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(wbo2_ctx->heater.tim_base_freq == 0, err = E_FAULT);

    err = cj125_heater_init(wbo2_ctx->ctx, &wbo2_ctx->heater);
    BREAK_IF(err != E_OK);


    err = ecu_config_gpio_input_get_id(wbo2_ctx->input_ua, &wbo2_ctx->input_id_ua);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_get_id(wbo2_ctx->input_ur, &wbo2_ctx->input_id_ur);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_get_id(wbo2_ctx->input_ref, &wbo2_ctx->input_id_ref);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_get_id(wbo2_ctx->input_pwr, &wbo2_ctx->input_id_pwr);
    BREAK_IF(err != E_OK);

    err = ecu_config_gpio_input_lock(wbo2_ctx->input_ua);
    BREAK_IF(err != E_OK && err != E_BUSY);
    err = ecu_config_gpio_input_lock(wbo2_ctx->input_ur);
    BREAK_IF(err != E_OK && err != E_BUSY);
    err = ecu_config_gpio_input_lock(wbo2_ctx->input_ref);
    BREAK_IF(err != E_OK && err != E_BUSY);
    err = ecu_config_gpio_input_lock(wbo2_ctx->input_pwr);
    BREAK_IF(err != E_OK && err != E_BUSY);

    err = ecu_config_gpio_input_set_mode(wbo2_ctx->input_ua, ECU_GPIO_INPUT_TYPE_ANALOG);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_set_mode(wbo2_ctx->input_ur, ECU_GPIO_INPUT_TYPE_ANALOG);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_set_mode(wbo2_ctx->input_ref, ECU_GPIO_INPUT_TYPE_ANALOG);
    BREAK_IF(err != E_OK);
    err = ecu_config_gpio_input_set_mode(wbo2_ctx->input_pwr, ECU_GPIO_INPUT_TYPE_ANALOG);
    BREAK_IF(err != E_OK);

    err = ecu_loop_register_slow((ecu_loop_cb_t)ecu_devices_wbo2_update_voltages_cb, wbo2_ctx, ECU_WBO2_VOLTAGE_UPDATE_PERIOD);
    BREAK_IF(err != E_OK);

    err = ecu_devices_set_device_enabled(ECU_DEVICE_TYPE_WBO2, instance, false);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_get_default_config(ecu_device_wbo2_t instance, cj125_config_t *config)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX || config == NULL, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    memcpy(config, &wbo2_ctx->config_default, sizeof(cj125_config_t));

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_configure(ecu_device_wbo2_t instance, const cj125_config_t *config)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX || config == NULL, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    err = cj125_configure(wbo2_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_devices_set_device_enabled(ECU_DEVICE_TYPE_WBO2, instance, wbo2_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_reset(ecu_device_wbo2_t instance)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    err = cj125_reset(wbo2_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_set_heatup(ecu_device_wbo2_t instance, cj125_heatup_type_t type)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    err = cj125_set_heatup(wbo2_ctx->ctx, type);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_get_data(ecu_device_wbo2_t instance, cj125_data_t *data)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX || data == NULL, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    err = cj125_get_data(wbo2_ctx->ctx, data);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_devices_wbo2_get_diag(ecu_device_wbo2_t instance, cj125_diag_t *diag)
{
  error_t err = E_OK;
  ecu_devices_wbo2_ctx_t *wbo2_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX || diag == NULL, err = E_PARAM);

    wbo2_ctx = &ecu_devices_wbo2_ctx[instance];

    err = cj125_get_diag(wbo2_ctx->ctx, diag);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
