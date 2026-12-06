/*
 * config_etc.c
 *
 *  Created on: May 15, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_etc.h"
#include "config_extern.h"
#include "compiler.h"

#include "powermoding_defines.h"

typedef struct {
    etc_config_t config_default;
    etc_init_ctx_t init;
    etc_ctx_t *ctx;
}ecu_modules_etc_ctx_t;

static const etc_config_t ecu_modules_etc_config_default = {
    .power_voltage_pin = ECU_IN_PORT2_VIGN,
    .pwm_freq = 4000,
    .dir_inverted = false,

    .pid_position = {
        .Kp = 300.0,
        .Ki = 0.0f,
        .Kd = 1.20f,
    },
    .pid_speed = {
        .Kp = 0.003f,
    },

    .motor_reach_threshold = 4.0f,
    .motor_reach_timeout = 200 * TIME_US_IN_MS,

    .spring_below_parking = {
        .deadband = 0.05f,
        .points_count = 4,
        .points = {
          { .position = 1.0f, .effort_tension = -0.35f, .effort_relaxation = -0.28f },
          { .position = 5.0f, .effort_tension = -0.35f, .effort_relaxation = -0.25f },
          { .position = 7.0f, .effort_tension = -0.35f, .effort_relaxation = -0.25f },
          { .position = 8.0f, .effort_tension = -0.20f, .effort_relaxation = -0.14f },
        },
    },
    .spring_above_parking = {
        .deadband = 0.05f,
        .points_count = 6,
        .points = {
          { .position = 9.0f,  .effort_tension = 0.30f, .effort_relaxation = 0.25f },
          { .position = 10.0f, .effort_tension = 0.30f, .effort_relaxation = 0.28f },
          { .position = 15.0f, .effort_tension = 0.30f, .effort_relaxation = 0.28f },
          { .position = 25.0f, .effort_tension = 0.32f, .effort_relaxation = 0.28f },
          { .position = 50.0f, .effort_tension = 0.43f, .effort_relaxation = 0.32f },
          { .position = 90.0f, .effort_tension = 0.60f, .effort_relaxation = 0.48f },
        },
    },

    .relaxation_brake_deceleration = 30000.0f,
    .tensioning_brake_deceleration = 100000.0f,
    .approach_brake_distance = 40.0f,
};

POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_ETCx, ECU_MODULE_ETC_1);
POWERMODING_FUNCS_DEFINE(static, POWERMODING_USER_ETCx, ECU_MODULE_ETC_2);

static RAM_SECTION ecu_modules_etc_ctx_t ecu_modules_etc_ctx[ECU_MODULE_ETC_MAX] = {
    [ECU_MODULE_ETC_1] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_ETCx, ECU_MODULE_ETC_1),
      },
      .config_default = ecu_modules_etc_config_default,
    },
    [ECU_MODULE_ETC_2] = {
      .init = {
          .powermoding_funcs = POWERMODING_FUNCS_DEFINITIONS(POWERMODING_USER_ETCx, ECU_MODULE_ETC_2),
      },
      .config_default = ecu_modules_etc_config_default,
    },
};

static const bool ecu_sensors_etc_enabled_default[ECU_MODULE_ETC_MAX] = {
    [ECU_MODULE_ETC_1] = true,
    [ECU_MODULE_ETC_2] = false
};

static const ecu_sensor_tps_t ecu_sensors_etc_tps_default[ECU_MODULE_ETC_MAX] = {
    [ECU_MODULE_ETC_1] = ECU_SENSOR_TPS_1,
    [ECU_MODULE_ETC_2] = ECU_SENSOR_TPS_2
};

static const ecu_device_motor_t ecu_sensors_etc_motor_default[ECU_MODULE_ETC_MAX] = {
    [ECU_MODULE_ETC_1] = ECU_DEVICE_MOTOR_1,
    [ECU_MODULE_ETC_2] = ECU_DEVICE_MOTOR_2
};

error_t ecu_modules_etc_init(ecu_module_etc_t instance, etc_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX || ctx == NULL, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];
    etc_ctx->ctx = ctx;

    etc_ctx->config_default.enabled = ecu_sensors_etc_enabled_default[instance];
    etc_ctx->config_default.sensor_tps = ecu_sensors_etc_tps_default[instance];
    etc_ctx->config_default.device_motor = ecu_sensors_etc_motor_default[instance];

    err = etc_init(etc_ctx->ctx, &etc_ctx->init);
    BREAK_IF(err != E_OK);

    memcpy(&etc_ctx->ctx->config, &etc_ctx->config_default, sizeof(etc_config_t));

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_ETC, instance, false);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_etc_get_default_config(ecu_module_etc_t instance, etc_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX || config == NULL, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    memcpy(config, &etc_ctx->config_default, sizeof(etc_config_t));

  } while(0);

  return err;
}

error_t ecu_modules_etc_configure(ecu_module_etc_t instance, const etc_config_t *config)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX || config == NULL, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    err = etc_configure(etc_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_modules_set_module_enabled(ECU_MODULE_TYPE_ETC, instance, etc_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_modules_etc_reset(ecu_module_etc_t instance)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    err = etc_reset(etc_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_modules_etc_set_enabled(ecu_module_etc_t instance, bool enabled)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    etc_ctx->ctx->data.enabled = enabled;

  } while(0);

  return err;
}

error_t ecu_modules_etc_set_target_position(ecu_module_etc_t instance, float position)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    etc_ctx->ctx->data.target_position = position;
    etc_ctx->ctx->data.target_by_area = false;

  } while(0);

  return err;
}

error_t ecu_modules_etc_set_target_area(ecu_module_etc_t instance, float geometric_area)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    etc_ctx->ctx->data.target_area = geometric_area;
    etc_ctx->ctx->data.target_by_area = true;

  } while(0);

  return err;
}

error_t ecu_modules_etc_get_data(ecu_module_etc_t instance, etc_data_t *data)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    err = etc_get_data(etc_ctx->ctx, data);

  } while(0);

  return err;
}

error_t ecu_modules_etc_get_diag(ecu_module_etc_t instance, etc_diag_t *diag)
{
  error_t err = E_OK;
  ecu_modules_etc_ctx_t *etc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);

    etc_ctx = &ecu_modules_etc_ctx[instance];

    err = etc_get_diag(etc_ctx->ctx, diag);

  } while(0);

  return err;
}
