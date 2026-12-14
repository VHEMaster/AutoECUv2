/*
 * config_temperature.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include <string.h>
#include "config_temperature.h"
#include "config_sensors.h"
#include "compiler.h"

typedef struct {
    const temperature_config_t *config;
    ecu_gpio_input_pin_t input_pin;
    bool enabled;
}ecu_sensors_temperature_preset_t;

static const temperature_config_t ecu_sensors_ect_config_default = {
    .signal_resistance_to_value = {
        .table = {
            .items = 24,
            .input = {
                80, 102, 133, 177,
                241, 332, 467, 667,
                973, 1188, 1459, 2238,
                2796, 3520, 4450, 5670,
                7280, 9420, 12300, 16180,
                21450, 28680, 52700, 100700
            },
            .output = {
                128, 120, 110, 100,
                90, 80, 70, 60,
                50, 45, 40, 30,
                25, 20, 15, 10,
                5, 0, -5, -10,
                -15, -20, -30, -40
            },
        },
        .input_low = 60,
        .input_high = 130000,
    },
    .signal_resistance_calculated = {
        .calibration_resistance = 2796,
        .calibration_temperature = 25,
        .thermistor_beta = 4100,
    },
    .slew_rate = 10.0f,
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = TEMPERATURE_SIGNAL_MODE_RESISTANCE,
    .calc_mode = TEMPERATURE_CALC_MODE_TABLE_REF_VALUE,
};

/* Parameters for sensor Valeo 96646125 :
    .signal_resistance_to_value = {
        .table = {
            .items = 28,
            .input = {
                317, 407, 529, 698,
                934, 1270, 1760, 2490,
                2980, 3590, 4350, 5300,
                6510, 8040, 10000, 12500,
                15800, 20200, 25900, 33600,
                44000, 58200, 77900, 105000,
                144000, 200000, 282000, 402000
            },
            .output = {
                130, 120, 110, 100,
                90, 80, 70, 60,
                55, 50, 45, 40,
                35, 30, 25, 20,
                15, 10, 5, 0,
                -5, -10, -15, -20,
                -25, -30, -35, -40
            },
        },
        .input_low = 250,
        .input_high = 450000,
    },
    .signal_resistance_calculated = {
        .calibration_resistance = 10000,
        .calibration_temperature = 25,
        .thermistor_beta = 3950,
    },
 */

/* Parameters for sensor Bosch 0281006059 :
    .signal_resistance_to_value = {
        .table = {
            .items = 20,
            .input = {
                57, 71, 89, 113, 144,
                187, 243, 323, 436, 596,
                834, 1175, 1707, 2500, 3792,
                5896, 9397, 15462, 26114, 45313
            },
            .output = {
                150, 140, 130, 120, 110,
                100, 90, 80, 70, 60,
                50, 40, 30, 20, 10,
                0, -10, -20, -30, -40
            },
        },
        .input_low = 40,
        .input_high = 50000,
    },
    .signal_resistance_calculated = {
        .calibration_resistance = 2500,
        .calibration_temperature = 20,
        .thermistor_beta = 3450,
    },
 */

static const temperature_config_t ecu_sensors_iat_config_default = {
    .signal_resistance_to_value = {
        .table = {
            .items = 28,
            .input = {
                89.30f, 112.7f, 144.2f, 186.6f,
                243.2f, 322.5f, 435.7f, 595.5f,
                702.8f, 833.9f, 987.6f, 1175,
                1412, 1707, 2057, 2500,
                3069, 3792, 4712, 5896,
                7415, 9397, 12002, 15462,
                20003, 26114, 34281, 45313
            },
            .output = {
                130, 120, 110, 100,
                90, 80, 70, 60,
                55, 50, 45, 40,
                35, 30, 25, 20,
                15, 10, 5, 0,
                -5, -10, -15, -20,
                -25, -30, -35, -40
            },
        },
        .input_low = 60,
        .input_high = 90000,
    },
    .signal_resistance_calculated = {
        .calibration_resistance = 2057,
        .calibration_temperature = 25,
        .thermistor_beta = 3500,
    },
    .slew_rate = 20.0f,
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = TEMPERATURE_SIGNAL_MODE_RESISTANCE,
    .calc_mode = TEMPERATURE_CALC_MODE_TABLE_REF_VALUE,
};

static const temperature_config_t ecu_sensors_fts_config_default = {
    .signal_resistance_to_value = {
        .table = {
            .items = 20,
            .input = {
                58.1f, 71.9f, 89.9f, 113.3f,
                144.5f, 186.6f, 244.0f, 323.4f,
                434.9f, 594.0f, 824.0f, 1167,
                1683, 2480, 3740, 5784,
                9195, 15067, 25524, 44864
            },
            .output = {
                150, 140, 130, 120,
                110, 100, 90, 80,
                70, 60, 50, 40,
                30, 20, 10, 0,
                -10, -20, -30, -40
            },
        },
        .input_low = 40,
        .input_high = 60000,
    },
    .signal_resistance_calculated = {
        .calibration_resistance = 2480,
        .calibration_temperature = 20,
        .thermistor_beta = 3490,
    },
    .slew_rate = 10.0f,
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = TEMPERATURE_SIGNAL_MODE_RESISTANCE,
    .calc_mode = TEMPERATURE_CALC_MODE_TABLE_REF_VALUE,
};

static const temperature_config_t ecu_sensors_ots_config_default = {
    .signal_resistance_to_value = {
        .input_low = 10,
        .input_high = 21000,
    },
    .signal_resistance_calculated = {
        // Moderate quality OTS thermistor
        .calibration_resistance = 597,
        .calibration_temperature = 25.0f,
        .thermistor_beta = 4200,
        /*
          // Good one found on AliExpress
          .calibration_resistance = 61000,
          .calibration_temperature = 20.0f,
          .thermistor_beta = 4000,
        */
    },
    .slew_rate = 10.0f,
    .boot_time = 100 * TIME_US_IN_MS,
    .signal_mode = TEMPERATURE_SIGNAL_MODE_RESISTANCE,
    .calc_mode = TEMPERATURE_CALC_MODE_RESISTANCE_CALCULATED,
};

static const ecu_sensors_temperature_preset_t ecu_sensors_temperature_presets[ECU_SENSOR_TEMPERATURE_MAX] = {
    [ECU_SENSOR_TEMPERATURE_1] = {&ecu_sensors_ect_config_default, ECU_IN_PORT2_PIN3, true},
    [ECU_SENSOR_TEMPERATURE_2] = {&ecu_sensors_ect_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_TEMPERATURE_3] = {&ecu_sensors_iat_config_default, ECU_IN_PORT2_PIN12, true},
    [ECU_SENSOR_TEMPERATURE_4] = {&ecu_sensors_iat_config_default, ECU_IN_PORT1_PIN8, true},
    [ECU_SENSOR_TEMPERATURE_5] = {&ecu_sensors_ots_config_default, ECU_IN_PORT2_PIN3, false},
    [ECU_SENSOR_TEMPERATURE_6] = {&ecu_sensors_ots_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_TEMPERATURE_7] = {&ecu_sensors_fts_config_default, ECU_IN_NONE, false},
    [ECU_SENSOR_TEMPERATURE_8] = {&ecu_sensors_fts_config_default, ECU_IN_NONE, false},
};

error_t ecu_sensors_temperature_init(ecu_sensor_temperature_t instance, temperature_ctx_t *ctx)
{
  const temperature_init_ctx_t init = {0};

  RETURN_IF((unsigned)instance >= ECU_SENSOR_TEMPERATURE_MAX, E_PARAM);
  return temperature_init(ctx, &init);
}

error_t ecu_sensors_temperature_get_default_config(ecu_sensor_temperature_t instance, temperature_config_t *config)
{
  RETURN_IF((unsigned)instance >= ECU_SENSOR_TEMPERATURE_MAX || config == NULL, E_PARAM);

  const ecu_sensors_temperature_preset_t *preset = &ecu_sensors_temperature_presets[instance];
  memcpy(config, preset->config, sizeof(*config));
  config->enabled = preset->enabled;
  config->input_pin = preset->input_pin;

  return E_OK;
}

error_t ecu_sensors_temperature_configure(ecu_sensor_temperature_t instance, const temperature_config_t *config)
{
  RETURN_IF(config == NULL, E_PARAM);

  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_TEMPERATURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  err = temperature_configure(ctx, config);
  (void)ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_TEMPERATURE, instance, err == E_OK && config->enabled);
  return err;
}

error_t ecu_sensors_temperature_reset(ecu_sensor_temperature_t instance)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_TEMPERATURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  err = temperature_reset(ctx);
  (void)ecu_sensors_set_sensor_enabled(ECU_SENSOR_TYPE_TEMPERATURE, instance, false);
  return err;
}

error_t ecu_sensors_temperature_get_value(ecu_sensor_temperature_t instance, temperature_data_t *data)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_TEMPERATURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  return temperature_get_value(ctx, data);
}

error_t ecu_sensors_temperature_get_diag(ecu_sensor_temperature_t instance, temperature_diag_t *diag)
{
  void *ctx;
  error_t err = ecu_sensors_get_sensor_ctx(ECU_SENSOR_TYPE_TEMPERATURE, instance, &ctx);
  RETURN_IF(err != E_OK, err);

  return temperature_get_diag(ctx, diag);
}
