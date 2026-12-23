/*
 * calcdata_sensor_steps.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_sensor_steps.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

#include "math_fast.h"

typedef struct {
    ecu_core_calcdata_io_role_t role;
    ecu_config_io_instance_t slot;
    uint32_t parameter;
    uint32_t trusted;
}ecu_core_calcdata_sensor_binding_t;

typedef enum {
  CALCDATA_SENSORS_STEP_ECT,
  CALCDATA_SENSORS_STEP_IAT,
  CALCDATA_SENSORS_STEP_BPS,
  CALCDATA_SENSORS_STEP_APS,
  CALCDATA_SENSORS_STEP_MAP,
  CALCDATA_SENSORS_STEP_THROTTLE,
  CALCDATA_SENSORS_STEP_TPS,
  CALCDATA_SENSORS_STEP_MAF,
  CALCDATA_SENSORS_STEP_FPS,
  CALCDATA_SENSORS_STEP_FTS,
  CALCDATA_SENSORS_STEP_BAROMETRIC,
}ecu_core_calcdata_sensors_step_t;

static error_t sensor_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void sensor_read(ecu_core_ctx_t *ctx, const void *userdata);
static void sensor_ect(ecu_core_ctx_t *ctx, const void *userdata);
static void sensor_iat(ecu_core_ctx_t *ctx, const void *userdata);
static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata);
static void sensor_barometric(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_sensor_binding_t sensor_ect_binding = {
    .role = CALCDATA_IO_ROLE_ECT,
    .slot = 0,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_iat_binding = {
    .role = CALCDATA_IO_ROLE_IAT,
    .slot = 0,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_bps_binding = {
    .role = CALCDATA_IO_ROLE_BPS,
    .slot = ECU_CONFIG_IO_BPS_PRIMARY,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_aps_binding = {
    .role = CALCDATA_IO_ROLE_APS,
    .slot = ECU_CONFIG_IO_APS_ACCELERATOR,
    .parameter = ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION,
    .trusted = ECU_SENSOR_APS_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_map_binding = {
    .role = CALCDATA_IO_ROLE_MAP,
    .slot = ECU_CONFIG_IO_MAP_MANIFOLD,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_tps_binding = {
    .role = CALCDATA_IO_ROLE_TPS,
    .slot = ECU_CONFIG_IO_TPS_PRIMARY,
    .parameter = ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION,
    .trusted = ECU_SENSOR_TPS_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_maf_binding = {
    .role = CALCDATA_IO_ROLE_MAF,
    .slot = ECU_CONFIG_IO_MAF_PRIMARY,
    .parameter = ECU_SENSOR_MAF_READ_PARAM_MASSAIRFLOW,
    .trusted = ECU_SENSOR_MAF_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_fps_binding = {
    .role = CALCDATA_IO_ROLE_FPS,
    .slot = ECU_CONFIG_IO_FPS_PRIMARY,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_sensor_binding_t sensor_fts_binding = {
    .role = CALCDATA_IO_ROLE_FTS,
    .slot = ECU_CONFIG_IO_FTS_PRIMARY,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_ect_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_iat_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TEMPERATURE
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TRUSTED
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_bps_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BPS_PRESSURE
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_aps_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_map_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_tps_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_maf_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAF_MASSAIRFLOW
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_fps_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_FPS_PRESSURE
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_fts_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_FTS_TEMPERATURE
        }
    },
};

static const ecu_core_calcdata_dependency_t sensors_barometric_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BPS_PRESSURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t sensors_barometric_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_throttle_binding = {
    .role = CALCDATA_IO_ROLE_MAP,
    .slot = ECU_CONFIG_IO_MAP_THROTTLE,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_throttle_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_THROTTLE_PRESSURE
        }
    },
};

static const ecu_core_calcdata_step_t sensors_steps[] = {
    {
        .id = CALCDATA_SENSORS_STEP_THROTTLE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_throttle_binding,
        .outputs = sensors_throttle_outputs,
        .outputs_count = ITEMSOF(sensors_throttle_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_ECT,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_ect,
        .configure = sensor_configure,
        .userdata = &sensor_ect_binding,
        .outputs = sensors_ect_outputs,
        .outputs_count = ITEMSOF(sensors_ect_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_IAT,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_iat,
        .configure = sensor_configure,
        .userdata = &sensor_iat_binding,
        .outputs = sensors_iat_outputs,
        .outputs_count = ITEMSOF(sensors_iat_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_BPS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_bps_binding,
        .outputs = sensors_bps_outputs,
        .outputs_count = ITEMSOF(sensors_bps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_APS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_aps_binding,
        .outputs = sensors_aps_outputs,
        .outputs_count = ITEMSOF(sensors_aps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_MAP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_map_binding,
        .outputs = sensors_map_outputs,
        .outputs_count = ITEMSOF(sensors_map_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_TPS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_tps_binding,
        .outputs = sensors_tps_outputs,
        .outputs_count = ITEMSOF(sensors_tps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_maf,
        .configure = sensor_configure,
        .userdata = &sensor_maf_binding,
        .outputs = sensors_maf_outputs,
        .outputs_count = ITEMSOF(sensors_maf_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_FPS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_fps_binding,
        .outputs = sensors_fps_outputs,
        .outputs_count = ITEMSOF(sensors_fps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_FTS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = sensor_configure,
        .userdata = &sensor_fts_binding,
        .outputs = sensors_fts_outputs,
        .outputs_count = ITEMSOF(sensors_fts_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_BAROMETRIC,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_barometric,
        .dependencies = sensors_barometric_dependencies,
        .dependencies_count = ITEMSOF(sensors_barometric_dependencies),
        .outputs = sensors_barometric_outputs,
        .outputs_count = ITEMSOF(sensors_barometric_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_sensors = {
    .id = CALCDATA_NODE_SENSORS,
    .steps = sensors_steps,
    .steps_count = ITEMSOF(sensors_steps),
};

static error_t sensor_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  const ecu_core_calcdata_sensor_binding_t *sensor = builder->instance->userdata;
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_IO,
          .io = {
              .role = sensor->role,
              .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
              .read_write = ECU_COMMON_READ
          }
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  uint32_t end = sensor->slot + 1;
  error_t err = E_OK;

  do {
    if(sensor->role == CALCDATA_IO_ROLE_ECT) {
      end = ECU_CONFIG_IO_ECT_MAX;
    } else if(sensor->role == CALCDATA_IO_ROLE_IAT) {
      end = ECU_CONFIG_IO_IAT_MAX;
    }
    for(uint32_t i = sensor->slot; i < end; i++) {
      input.parameter.io.slot = i;
      input.parameter.io.parameter = sensor->parameter;
      err = calcdata_builder_input(builder, &input);
      if(err == E_NOTRDY) {
        err = E_OK;
        continue;
      }
      BREAK_IF(err != E_OK);
      input.parameter.io.parameter = sensor->trusted;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
      if(sensor->role == CALCDATA_IO_ROLE_IAT) {
        builder->instance->userdata = &ctx->calibration->calcdata.setup.iat_model.sensors[i];
        break;
      }
    }
  } while(0);

  return err;
}

static ecu_core_runtime_value_ctx_t sensor_value(const ecu_core_calcdata_instance_t *step, uint32_t index)
{
  ecu_core_runtime_value_ctx_t value = {0};
  const ecu_core_runtime_value_ctx_t *trusted;

  if(index < step->inputs_count) {
    value = *step->inputs[index].value;
    trusted = step->inputs[index + 1].value;
    value.valid &= trusted->valid && trusted->value == ECU_RUNTIME_PARAMETER_TRUE;
  }
  return value;
}

static void sensor_read(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  calcdata_step_publish(ctx, step, 0, sensor_value(step, 0));
}

static void sensor_ect(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_config_calcdata_setup_ect_t *ect = &ctx->calibration->calcdata.setup.ect_model;
  ecu_core_runtime_value_ctx_t result = {0};
  uint32_t count = 0;
  ecu_core_runtime_value_ctx_t input;
  float delta;

  for(uint32_t i = 0; i < step->inputs_count; i += 2) {
    input = sensor_value(step, i);

    if(input.valid) {
      if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MAXIMAL) {
        // Preserve the historical minimum until the calibration policy is changed.
        if(!count || result.value > input.value) {
          result.value = input.value;
        }
      } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
        result.value += input.value;
      } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
        delta = input.value - ect->rms_min;
        if(delta > 0.0f) {
          result.value += delta * delta;
        }
      }
      count++;
    }
  }
  if(count) {
    result.valid = true;
    if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
      result.value /= count;
    } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
      result.value = fast_sqrt(result.value / count) + ect->rms_min;
    }
  }
  calcdata_step_publish(ctx, step, 0, result);
}

static void sensor_iat(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  ecu_core_runtime_banked_source_bank_iat_ctx_t *state = &ctx->runtime.banked.source.banks[bank].data_iat;
  ecu_core_runtime_value_ctx_t temperature = {0};
  ecu_core_runtime_value_ctx_t trusted = {0};
  ecu_core_runtime_value_ctx_t type = {0};
  const ecu_config_calcdata_setup_iat_sensor_t *sensor;
  ecu_config_io_iat_t slot;

  if(step->inputs_count) {
    sensor = step->userdata;
    slot = sensor - ctx->calibration->calcdata.setup.iat_model.sensors;

    trusted = *step->inputs[1].value;
    if(sensor_value(step, 0).valid) {
      state->active_type = slot;
    }
    if(state->active_type == slot) {
      temperature = *step->inputs[0].value;
      type.valid = true;
      type.value = slot;
    }
  }
  calcdata_step_publish(ctx, step, 0, temperature);
  calcdata_step_publish(ctx, step, 1, type);
  calcdata_step_publish(ctx, step, 2, trusted);
}

static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t value = sensor_value(step, 0);
  uint32_t count = 0;
  ecu_sensor_maf_t channel;

  if(step->inputs_count) {
    for(ecu_bank_t i = 0; i < ctx->runtime.global.banks_count; i++) {
      channel = ctx->calibration->io.banked.global.common.sensor_maf[ECU_CONFIG_IO_MAF_PRIMARY];
      if(channel >= ECU_SENSOR_MAF_MAX) {
        channel = ctx->calibration->io.banked.banks[i].common.sensor_maf[ECU_CONFIG_IO_MAF_PRIMARY];
      }
      if(channel == step->inputs[0].id.bitfield.instance) {
        count++;
      }
    }
    if(count) {
      value.value /= count;
    }
  }
  calcdata_step_publish(ctx, step, 0, value);
}

static void sensor_barometric(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *bps = step->inputs[0].value;
  ecu_core_runtime_value_ctx_t result = {
      .valid = true,
      .value = bps->valid ? bps->value : 1.0f
  };

  calcdata_step_publish(ctx, step, 0, result);
}

error_t calcdata_sensors_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_sensors;
  } while(0);

  return err;
}
