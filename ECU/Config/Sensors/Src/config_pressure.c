/*
 * config_pressure.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_pressure.h"
#include "config_sensors.h"
#include "compiler.h"

typedef struct {
    const pressure_config_t *config;
    ecu_gpio_input_pin_t input_pin;
    bool enabled;
}ecu_sensors_pressure_preset_t;

/* Parameters for sensor Bosch 0281006059 :
    .signal_to_value[PRESSURE_SIGNAL_MODE_VOLTAGE] = {
        .input_low = 0.150f,
        .input_high = 4.800f,
        .input_step = 5.0f / 256,
        .gain = 0.8773f,
        .offset = 0.071f,
    },
*/

/* Parameters for sensor Bosch 0261230119 :
    .signal_to_value[PRESSURE_SIGNAL_MODE_VOLTAGE] = {
        .input_low = 0.150f,
        .input_high = 4.900f,
        .input_step = 5.0f / 256,
        .gain = 0.659f,
        .offset = -0.064f,
    },
*/

static const pressure_config_t ecu_sensors_map_config_default = {
    .signal_to_value[PRESSURE_SIGNAL_MODE_VOLTAGE] = {
        .input_low = 0.05f,
        .input_high = 5.00f,
        .input_step = 5.0f / 256,
        .gain = 0.19f,
        .offset = 0.10f,
    },
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = PRESSURE_SIGNAL_MODE_VOLTAGE,
    .calc_mode = PRESSURE_CALC_MODE_OFFSET_GAIN,
};

static const pressure_config_t ecu_sensors_ops_config_default = {
    .signal_to_value[PRESSURE_SIGNAL_MODE_RESISTANCE] = {
        .table = {
            .items = 20,
            .input = {
                0.0f, 3.0f, 4.1f, 7.6f,
                11.9f, 16.4f, 23.1f, 28.5f,
                31.7f, 35.2f, 39.9f, 48.3f,
                56.6f, 65.0, 81.0f, 97.0f,
                115.0f, 132.0f, 150.0f, 160.0f
            },
            .output = {
                0.0f, 0.0f, 0.4f, 0.6f,
                0.8f, 1.0f, 1.4f, 1.8f,
                2.0f, 2.2f, 2.5f, 3.0f,
                3.5f, 4.0f, 5.0f, 6.0f,
                7.0f, 8.0f, 9.0f, 10.0f
            },
        },
        .input_low = 1.5f,
        .input_high = 200,
    },
    .signal_to_value[PRESSURE_SIGNAL_MODE_VOLTAGE] = {
        .table = {
            .items = 4,
            .input = {
                0.0f, 0.5f, 2.5f, 4.5f, 5.0f
            },
            .output = {
                0.0f, 0.0f, 5.0f, 10.0f, 10.0f
            },
        },
        .input_low = 0.4f,
        .input_high = 4.8f,
    },
    .slew_rate = 10.0f,
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = PRESSURE_SIGNAL_MODE_VOLTAGE,
    .calc_mode = PRESSURE_CALC_MODE_TABLE_REF_VALUE,
};

static const pressure_config_t ecu_sensors_fps_config_default = {
    .signal_to_value[PRESSURE_SIGNAL_MODE_VOLTAGE] = {
        .input_low = 0.150f,
        .input_high = 4.900f,
        .input_step = 5.0f / 256,
        .gain = 2.5f,
        .offset = -1.25f,
    },
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = PRESSURE_SIGNAL_MODE_VOLTAGE,
    .calc_mode = PRESSURE_CALC_MODE_OFFSET_GAIN,
};

static const ecu_sensors_pressure_preset_t ecu_sensors_pressure_presets[ECU_SENSOR_PRESSURE_MAX] = {
    [ECU_SENSOR_PRESSURE_1] = {&ecu_sensors_map_config_default, ECU_IN_PORT2_PIN10, true},
    [ECU_SENSOR_PRESSURE_2] = {&ecu_sensors_map_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_PRESSURE_3] = {&ecu_sensors_map_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_PRESSURE_4] = {&ecu_sensors_map_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_PRESSURE_5] = {&ecu_sensors_ops_config_default, ECU_IN_PORT2_PIN3, false},
    [ECU_SENSOR_PRESSURE_6] = {&ecu_sensors_ops_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_PRESSURE_7] = {&ecu_sensors_fps_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_PRESSURE_8] = {&ecu_sensors_fps_config_default, ECU_IN_NONE, false},
};

error_t ecu_sensors_pressure_init(ecu_sensor_pressure_t instance, pressure_ctx_t *ctx)
{
  const pressure_init_ctx_t init = {0};

  RETURN_IF((unsigned)instance >= ECU_SENSOR_PRESSURE_MAX, E_PARAM);
  return pressure_init(ctx, &init);
}

error_t ecu_sensors_pressure_get_default_config(ecu_sensor_pressure_t instance, pressure_config_t *config)
{
  RETURN_IF((unsigned)instance >= ECU_SENSOR_PRESSURE_MAX || config == NULL, E_PARAM);

  const ecu_sensors_pressure_preset_t *preset = &ecu_sensors_pressure_presets[instance];
  memcpy(config, preset->config, sizeof(*config));
  config->enabled = preset->enabled;
  config->input_pin = preset->input_pin;

  return E_OK;
}

error_t ecu_sensors_pressure_configure(ecu_sensor_pressure_t instance, const pressure_config_t *config)
{
  RETURN_IF(config == NULL, E_PARAM);

  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_PRESSURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  err = pressure_configure(ctx, config);
  (void)ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_PRESSURE, instance, err == E_OK && config->enabled);
  return err;
}

error_t ecu_sensors_pressure_reset(ecu_sensor_pressure_t instance)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_PRESSURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  err = pressure_reset(ctx);
  (void)ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_PRESSURE, instance, false);
  return err;
}

error_t ecu_sensors_pressure_get_value(ecu_sensor_pressure_t instance, pressure_data_t *data)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_PRESSURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  return pressure_get_value(ctx, data);
}

error_t ecu_sensors_pressure_get_diag(ecu_sensor_pressure_t instance, pressure_diag_t *diag)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_PRESSURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  return pressure_get_diag(ctx, diag);
}
