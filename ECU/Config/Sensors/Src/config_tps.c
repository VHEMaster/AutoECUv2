/*
 * config_tps.c
 *
 *  Created on: Apr 17, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_tps.h"
#include "config_extern.h"
#include "compiler.h"

typedef struct {
    tps_config_t config_default;
    tps_init_ctx_t init;
    tps_ctx_t *ctx;
}ecu_sensors_tps_ctx_t;

static const tps_config_t ecu_sensors_tps_config_default = {
    .signals_used_count = 2,
    .signals = {
        {
            .voltage_pos_min = 0.482f,
            .voltage_pos_max = 4.642f,

            .voltage_low_thr = 0.40f,
            .voltage_high_thr = 4.76f,
        },
        {
            .voltage_pos_min = 4.484f,
            .voltage_pos_max = 0.328f,

            .voltage_low_thr = 0.26f,
            .voltage_high_thr = 4.60f,
        },
    },
    .signals_position_imbalance_max = 1.0f,
    .signals_position_imbalance_timewindow = 5 * TIME_US_IN_MS,

    .position_min = 0.0f,
    .position_max = 107.0f,

    .position_min_clamp = 0.0f,
    .position_max_clamp = 100.0f,

    .slew_rate = 4000.0f,
    .dead_zone = 0.0f,

    .boot_time = 50 * TIME_US_IN_MS,

    .geometric_area_calc_type = TPS_CONFIG_GEOMETRIC_AREA_TYPE_BY_CALCULATION,
    .geometric_area = {
        .position_table = {
            0.0f, 0.8f, 1.6f, 2.4f, 3.2f, 4.1f, 5.1f, 6.3f,
            7.5f, 8.9f, 10.3f, 12.1f, 13.8f, 15.8f, 17.8f, 20.2f,
            22.5f, 25.3f, 28.1f, 31.2f, 34.4f, 38.5f, 42.7f, 47.2f,
            51.8f, 57.3f, 62.8f, 69.4f, 75.9f, 83.4f, 90.9f, 100.0f,
        },
        .area_table = {

        },
        .body_diameter = 60.0f,
        .shaft_diameter = 10.0f,
        .plate_thickness = 2.0f,
        .angle_closed_deg = 6.75f,
        .closed_area = 0.0f
    },
};

static const bool ecu_sensors_tps_enabled_default[ECU_SENSOR_TPS_MAX] = {
    [ECU_SENSOR_TPS_1] = true,
    [ECU_SENSOR_TPS_2] = false,
};

static const ecu_gpio_input_pin_t ecu_sensors_tps_input_pin_default[ECU_SENSOR_TPS_MAX][TPS_CONFIG_SIGNALS_MAX] = {
    [ECU_SENSOR_TPS_1] = { ECU_IN_PORT1_PIN9, ECU_IN_PORT1_PIN10 },
};

static RAM_SECTION ecu_sensors_tps_ctx_t ecu_sensors_tps_ctx[ECU_SENSOR_TPS_MAX] = {
    [ECU_SENSOR_TPS_1] = {
      .init = {

      },
      .config_default = ecu_sensors_tps_config_default,
    },
    [ECU_SENSOR_TPS_2] = {
      .init = {

      },
      .config_default = ecu_sensors_tps_config_default,
    },
};

error_t ecu_sensors_tps_init(ecu_sensor_tps_t instance, tps_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX || ctx == NULL, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];
    tps_ctx->ctx = ctx;

    tps_ctx->config_default.enabled = ecu_sensors_tps_enabled_default[instance];
    for(int i = 0; i < TPS_CONFIG_SIGNALS_MAX; i++) {
      tps_ctx->config_default.signals[i].input_pin = ecu_sensors_tps_input_pin_default[instance][i];
    }

    err = tps_init(tps_ctx->ctx, &tps_ctx->init);
    BREAK_IF(err != E_OK);

    memcpy(&tps_ctx->ctx->config, &tps_ctx->config_default, sizeof(tps_config_t));

    err = ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_TPS, instance, false);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_get_default_config(ecu_sensor_tps_t instance, tps_config_t *config)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX || config == NULL, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    memcpy(config, &tps_ctx->config_default, sizeof(tps_config_t));

  } while(0);

  return err;
}

error_t ecu_sensors_tps_configure(ecu_sensor_tps_t instance, const tps_config_t *config)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX || config == NULL, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_configure(tps_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_TPS, instance, tps_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_reset(ecu_sensor_tps_t instance)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_reset(tps_ctx->ctx);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_get_value(ecu_sensor_tps_t instance, tps_data_t *data)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_get_value(tps_ctx->ctx, data);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_get_diag(ecu_sensor_tps_t instance, tps_diag_t *diag)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_get_diag(tps_ctx->ctx, diag);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_get_position_from_area(ecu_sensor_tps_t instance, float geometric_area, float *p_position)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_get_position_from_area(tps_ctx->ctx, geometric_area, p_position);

  } while(0);

  return err;
}

error_t ecu_sensors_tps_get_area_from_position(ecu_sensor_tps_t instance, float position, float *p_geometric_area)
{
  error_t err = E_OK;
  ecu_sensors_tps_ctx_t *tps_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_PARAM);

    tps_ctx = &ecu_sensors_tps_ctx[instance];

    err = tps_get_area_from_position(tps_ctx->ctx, position, p_geometric_area);

  } while(0);

  return err;
}
