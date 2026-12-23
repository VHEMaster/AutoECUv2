/*
 * calcdata_tables.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_tables.h"
#include "config_global.h"
#include "interpolation.h"

#define CALCDATA_AXES_MAX 96

typedef struct {
    const ecu_core_runtime_value_ctx_t *source;
    const float *points;
    uint32_t size;
    sMathInterpolateInput interpolation;
    bool ready;
}ecu_core_calcdata_axis_t;

typedef struct {
    const ecu_config_calcdata_table_t *config;
    const float *data;
    ecu_core_calcdata_axis_t *x;
    ecu_core_calcdata_axis_t *y;
}ecu_core_calcdata_table_t;

typedef bool (*ecu_core_calcdata_table_enabled_func_t)(const ecu_config_calcdata_t *config);

static BSS_SECTION ecu_core_calcdata_axis_t axes[CALCDATA_AXES_MAX];
static BSS_SECTION ecu_core_calcdata_table_t bindings[CALCDATA_TABLE_MAX][ECU_BANK_MAX];
static const ecu_config_calcdata_table_t *definitions;
static uint32_t axes_count;

// A map contains only data pointers. Axis bindings and graph edges are immutable.
static BSS_SECTION const float *map_data[CALCDATA_MAPS_MAX + 1][CALCDATA_TABLE_MAX];
static uint32_t map_count;
static uint32_t requested_map;
static uint32_t active_map;

error_t core_calcdata_map_request(uint32_t map)
{
  RETURN_IF(map > map_count, E_PARAM);
  __atomic_store_n(&requested_map, map, __ATOMIC_RELEASE);
  return E_OK;
}

uint32_t core_calcdata_map_active(void)
{
  return __atomic_load_n(&active_map, __ATOMIC_ACQUIRE);
}

uint32_t calcdata_tables_axes_count(void)
{
  return axes_count;
}

void calcdata_tables_begin(void)
{
  uint32_t next = __atomic_load_n(&requested_map, __ATOMIC_ACQUIRE);

  if(next != core_calcdata_map_active()) {
    for(uint32_t i = 0; i < CALCDATA_TABLE_MAX; i++) {
      for(ecu_bank_t bank = 0; bank < ECU_BANK_MAX; bank++) {
        bindings[i][bank].data = map_data[next][i];
      }
    }
    __atomic_store_n(&active_map, next, __ATOMIC_RELEASE);
  }
  for(uint32_t i = 0; i < axes_count; i++) {
    axes[i].ready = false;
  }
}

static const float *table_data(const ecu_config_tables_t *tables, ecu_config_tables_table_index_t index, uint32_t *size)
{
  if(index < 0 || index >= ECU_CONFIG_TABLE_MAX) {
    return NULL;
  }
  if(index < ECU_CONFIG_TABLE_2D_32X32_END) {
    *size = 32;
    return (const float *)&tables->tables_2d_32x32[index - ECU_CONFIG_TABLE_2D_32X32_START];
  }
  if(index < ECU_CONFIG_TABLE_2D_16X16_END) {
    *size = 16;
    return (const float *)&tables->tables_2d_16x16[index - ECU_CONFIG_TABLE_2D_16X16_START];
  }
  if(index < ECU_CONFIG_TABLE_2D_8X8_END) {
    *size = 8;
    return (const float *)&tables->tables_2d_8x8[index - ECU_CONFIG_TABLE_2D_8X8_START];
  }
  if(index < ECU_CONFIG_TABLE_1D_32_END) {
    *size = 32;
    return (const float *)&tables->tables_1d_32[index - ECU_CONFIG_TABLE_1D_32_START];
  }
  if(index < ECU_CONFIG_TABLE_1D_16_END) {
    *size = 16;
    return (const float *)&tables->tables_1d_16[index - ECU_CONFIG_TABLE_1D_16_START];
  }
  if(index < ECU_CONFIG_TABLE_1D_8_END) {
    *size = 8;
    return (const float *)&tables->tables_1d_8[index - ECU_CONFIG_TABLE_1D_8_START];
  }
  return NULL;
}

error_t calcdata_tables_reset(const ecu_config_engine_calibration_t *cal)
{
  const ecu_config_calcdata_t *config = &cal->calcdata;
  uint32_t size, base_size;

  RETURN_IF(config->maps_count > CALCDATA_MAPS_MAX, E_OVERFLOW);
  for(uint32_t i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
    RETURN_IF(config->setup.iat_model.sensors[i].alpha_blending.model >= CALCDATA_IAT_MODEL_MAX, E_PARAM);
  }
  definitions = config->tables;
  for(uint32_t i = 0; i < CALCDATA_TABLE_MAX; i++) {
    map_data[0][i] = table_data(&cal->tables, definitions[i].table_index, &size);
  }
  for(uint32_t i = 0; i < config->maps_count; i++) {
    const ecu_config_calcdata_map_t *map = &config->maps[i];

    RETURN_IF(map->count > CALCDATA_MAP_OVERRIDES_MAX, E_OVERFLOW);
    memcpy(map_data[i + 1], map_data[0], sizeof(map_data[0]));
    for(uint32_t j = 0; j < map->count; j++) {
      const ecu_config_calcdata_map_override_t *item = &map->overrides[j];
      const ecu_config_calcdata_table_t *base;
      const float *data;

      RETURN_IF(item->table >= CALCDATA_TABLE_MAX, E_PARAM);
      for(uint32_t k = 0; k < j; k++) {
        RETURN_IF(map->overrides[k].table == item->table, E_EXISTS);
      }
      base = &definitions[item->table];
      RETURN_IF(base->type != CALCDATA_OUTPUT_TYPE_1D && base->type != CALCDATA_OUTPUT_TYPE_2D, E_PARAM);
      RETURN_IF((base->type == CALCDATA_OUTPUT_TYPE_1D) != (base->table_index >= ECU_CONFIG_TABLE_1D_32_START), E_PARAM);
      RETURN_IF((base->type == CALCDATA_OUTPUT_TYPE_1D) != (item->table_index >= ECU_CONFIG_TABLE_1D_32_START), E_PARAM);
      RETURN_IF(table_data(&cal->tables, base->table_index, &base_size) == NULL, E_PARAM);
      data = table_data(&cal->tables, item->table_index, &size);
      RETURN_IF(data == NULL || size != base_size, E_PARAM);
      map_data[i + 1][item->table] = data;
    }
  }
  axes_count = 0;
  memset(bindings, 0, sizeof(bindings));
  map_count = config->maps_count;
  __atomic_store_n(&active_map, 0, __ATOMIC_RELEASE);
  __atomic_store_n(&requested_map, 0, __ATOMIC_RELEASE);
  return E_OK;
}

static error_t table_axis(ecu_core_calcdata_builder_t *builder, const ecu_config_calcdata_axis_t *axis,
    uint32_t size, ecu_core_calcdata_axis_t **result)
{
  ecu_core_calcdata_dependency_t dependency = {
      .parameter = axis->parameter,
      .time = axis->time
  };
  const ecu_core_runtime_value_ctx_t *source;
  const float *points;
  uint32_t length;
  error_t err;

  RETURN_IF(axis->table_index < ECU_CONFIG_TABLE_1D_32_START, E_PARAM);
  points = table_data(&builder->ctx->calibration->tables, axis->table_index, &length);
  RETURN_IF(points == NULL || size != length, E_PARAM);
  err = calcdata_builder_input(builder, &dependency);
  RETURN_IF(err != E_OK, err);
  source = builder->instance->inputs[builder->instance->inputs_count - 1].value;
  for(uint32_t i = 0; i < axes_count; i++) {
    if(axes[i].source == source && axes[i].points == points) {
      *result = &axes[i];
      return E_OK;
    }
  }

  for(uint32_t i = 1; i < length; i++) {
    RETURN_IF(!(points[i] > points[i - 1]), E_BADVALUE);
  }
  if(axes_count >= CALCDATA_AXES_MAX) {
    builder->scheduler->diagnostic.required = axes_count + 1;
    builder->scheduler->diagnostic.capacity = CALCDATA_AXES_MAX;
    return E_OVERFLOW;
  }
  *result = &axes[axes_count++];
  (*result)->source = source;
  (*result)->points = points;
  (*result)->size = size;
  return E_OK;
}

static bool table_uses_alpha(const ecu_config_calcdata_t *config, ecu_config_calcdata_iat_model_t model)
{
  for(uint32_t i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
    if(config->setup.iat_model.sensors[i].alpha_blending.model == model) {
      return !config->processing_flags.disable_air;
    }
  }
  return false;
}

static bool table_enabled_charge(const ecu_config_calcdata_t *config)
{
  return table_uses_alpha(config, CALCDATA_IAT_MODEL_CHARGE);
}

static bool table_enabled_maf(const ecu_config_calcdata_t *config)
{
  return table_uses_alpha(config, CALCDATA_IAT_MODEL_MAF);
}

static bool table_enabled_air(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_air;
}

static bool table_enabled_ignition(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_ignition;
}

static bool table_enabled_injection(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_injection;
}

static bool table_enabled_startup(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_startup;
}

static bool table_enabled_idle(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle;
}

static bool table_enabled_idle_stepper_rpm(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle && config->setup.idle.use_reg_pid_rpm &&
      config->setup.idle.regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER;
}

static bool table_enabled_idle_stepper_maf(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle && config->setup.idle.use_reg_pid_maf &&
      config->setup.idle.regulator_mode == CALCDATA_IDLE_REGULATOR_STEPPER;
}

static bool table_enabled_idle_etc_rpm(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle && config->setup.idle.use_reg_pid_rpm &&
      config->setup.idle.regulator_mode == CALCDATA_IDLE_REGULATOR_ETC;
}

static bool table_enabled_idle_etc_maf(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle && config->setup.idle.use_reg_pid_maf &&
      config->setup.idle.regulator_mode == CALCDATA_IDLE_REGULATOR_ETC;
}

static bool table_enabled_idle_ign(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_idle && config->setup.idle.use_ign_pid_rpm;
}

static bool table_enabled_etc(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_etc;
}

static bool table_enabled_always(const ecu_config_calcdata_t *config)
{
  return true;
}

static bool table_enabled_stepper(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_stepper;
}

static bool table_enabled_knockwindow(const ecu_config_calcdata_t *config)
{
  return !config->processing_flags.disable_knockwindow;
}

static const ecu_core_calcdata_table_enabled_func_t table_enabled[CALCDATA_TABLE_MAX] = {
    [CALCDATA_TABLE_IAT_ALPHA_CHARGE] = table_enabled_charge,
    [CALCDATA_TABLE_IAT_ALPHA_MAF] = table_enabled_maf,
    [CALCDATA_TABLE_IAT_DIRECT_INFLUENCE] = table_enabled_air,
    [CALCDATA_TABLE_VE_MAP] = table_enabled_air,
    [CALCDATA_TABLE_VE_TPS] = table_enabled_air,
    [CALCDATA_TABLE_IGNITION_ADVANCE] = table_enabled_ignition,
    [CALCDATA_TABLE_AIR_TO_FUEL_RATIO] = table_enabled_injection,
    [CALCDATA_TABLE_INJECTION_PHASE] = table_enabled_injection,
    [CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE] = table_enabled_ignition,
    [CALCDATA_TABLE_STARTUP_INJECTION_PHASE] = table_enabled_injection,
    [CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_COLD_INJ_CORR] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_COLD_INJ_TIME] = table_enabled_startup,
    [CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME] = table_enabled_startup,
    [CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR] = table_enabled_injection,
    [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_TARGET_RPM] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL] = table_enabled_idle,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P] = table_enabled_idle_stepper_rpm,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I] = table_enabled_idle_stepper_rpm,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D] = table_enabled_idle_stepper_rpm,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P] = table_enabled_idle_stepper_maf,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I] = table_enabled_idle_stepper_maf,
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D] = table_enabled_idle_stepper_maf,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P] = table_enabled_idle_etc_rpm,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I] = table_enabled_idle_etc_rpm,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D] = table_enabled_idle_etc_rpm,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P] = table_enabled_idle_etc_maf,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I] = table_enabled_idle_etc_maf,
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D] = table_enabled_idle_etc_maf,
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P] = table_enabled_idle_ign,
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I] = table_enabled_idle_ign,
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D] = table_enabled_idle_ign,
    [CALCDATA_TABLE_ETC_STOPPED_POS] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_RUNDOWN_POS] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_STARTUP_POS] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_IDLE_TARGET_POS] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_RUNNING_POS] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME] = table_enabled_etc,
    [CALCDATA_TABLE_ETC_APS_IGNITION_CTRL] = table_enabled_always,
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS] = table_enabled_stepper,
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS] = table_enabled_stepper,
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS] = table_enabled_stepper,
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME] = table_enabled_stepper,
    [CALCDATA_TABLE_KNOCK_WINDOW_START] = table_enabled_knockwindow,
    [CALCDATA_TABLE_KNOCK_WINDOW_END] = table_enabled_knockwindow,
};

static error_t table_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_id_t id = builder->instance->step->id;
  ecu_core_calcdata_table_t *table = &bindings[id][builder->instance->location.bank];
  const ecu_config_calcdata_table_t *config = &definitions[id];
  uint32_t size;
  error_t err;

  builder->disabled = !table_enabled[id](&ctx->calibration->calcdata);
  builder->virtual_outputs = true;
  RETURN_IF(builder->disabled, E_OK);
  builder->instance->userdata = table;
  table->config = config;
  RETURN_IF(config->type == CALCDATA_OUTPUT_TYPE_NONE || config->type == CALCDATA_OUTPUT_TYPE_FAILSAFE, E_OK);
  RETURN_IF(config->type != CALCDATA_OUTPUT_TYPE_1D && config->type != CALCDATA_OUTPUT_TYPE_2D, E_PARAM);
  RETURN_IF((config->type == CALCDATA_OUTPUT_TYPE_1D) != (config->table_index >= ECU_CONFIG_TABLE_1D_32_START), E_PARAM);
  table->data = table_data(&ctx->calibration->tables, config->table_index, &size);
  RETURN_IF(table->data == NULL, E_PARAM);
  err = table_axis(builder, &config->axis_x, size, &table->x);
  RETURN_IF(err != E_OK, err);
  if(config->type == CALCDATA_OUTPUT_TYPE_2D) {
    err = table_axis(builder, &config->axis_y, size, &table->y);
  }
  return err;
}

STATIC_INLINE void table_prepare_axis(ecu_core_calcdata_axis_t *axis)
{
  if(!axis->ready) {
    axis->interpolation = math_interpolate_input(axis->source->value, axis->points, axis->size);
    axis->ready = true;
  }
}

static void table_process(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_calcdata_table_t *table = step->userdata;
  const ecu_config_calcdata_table_t *config = table->config;
  ecu_core_runtime_value_ctx_t result = {
      .value = config->failsafe,
      .valid = config->type == CALCDATA_OUTPUT_TYPE_FAILSAFE
  };

  if(table->x && table->x->source->valid && (!table->y || table->y->source->valid)) {
    table_prepare_axis(table->x);
    if(table->y) {
      uint32_t size = table->x->size;

      table_prepare_axis(table->y);
      result.value = math_interpolate_2d_ex(&table->x->interpolation, &table->y->interpolation,
          size, (const float (*)[size])table->data, config->interpolation_limit);
    } else {
      result.value = math_interpolate_1d_ex(&table->x->interpolation, table->data, config->interpolation_limit);
    }
    result.valid = true;
  }
  (void)calcdata_step_publish(ctx, step, 0, result);
}

static const ecu_core_calcdata_parameter_ref_t table_outputs[CALCDATA_TABLE_MAX] = {
    [CALCDATA_TABLE_IAT_ALPHA_CHARGE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_CHARGE
        }
    },
    [CALCDATA_TABLE_IAT_ALPHA_MAF] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_MAF
        }
    },
    [CALCDATA_TABLE_IAT_DIRECT_INFLUENCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_DIRECT_INFLUENCE
        }
    },
    [CALCDATA_TABLE_VE_MAP] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_MAP
        }
    },
    [CALCDATA_TABLE_VE_TPS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_TPS
        }
    },
    [CALCDATA_TABLE_IGNITION_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE
        }
    },
    [CALCDATA_TABLE_AIR_TO_FUEL_RATIO] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_TO_FUEL_RATIO
        }
    },
    [CALCDATA_TABLE_INJECTION_PHASE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_PHASE
        }
    },
    [CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_IGNITION_ADVANCE
        }
    },
    [CALCDATA_TABLE_STARTUP_INJECTION_PHASE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_INJECTION_PHASE
        }
    },
    [CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_POS_INJ_INFLUENCE
        }
    },
    [CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_LARGE_INJ_CHARGE
        }
    },
    [CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE
        }
    },
    [CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_INJ_DURATION
        }
    },
    [CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_DURATION
        }
    },
    [CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_ADVANCE
        }
    },
    [CALCDATA_TABLE_STARTUP_COLD_INJ_CORR] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_CORR
        }
    },
    [CALCDATA_TABLE_STARTUP_COLD_INJ_TIME] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_TIME
        }
    },
    [CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_ECON_BYPASS_TIME
        }
    },
    [CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_WARMUP_IDLE_INJ_CORR
        }
    },
    [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_L
        }
    },
    [CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_H
        }
    },
    [CALCDATA_TABLE_IDLE_TARGET_RPM] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
        }
    },
    [CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE
        }
    },
    [CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW
        }
    },
    [CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_INITIAL_IGNITION_ADVANCE
        }
    },
    [CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TPS_IGNITION_CTRL
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_P
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_I
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_D
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_P
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_I
        }
    },
    [CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_D
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_P
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_I
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_D
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_P
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_I
        }
    },
    [CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_D
        }
    },
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_P
        }
    },
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_I
        }
    },
    [CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_D
        }
    },
    [CALCDATA_TABLE_ETC_STOPPED_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STOPPED_POS
        }
    },
    [CALCDATA_TABLE_ETC_RUNDOWN_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNDOWN_POS
        }
    },
    [CALCDATA_TABLE_ETC_STARTUP_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS
        }
    },
    [CALCDATA_TABLE_ETC_IDLE_TARGET_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_IDLE_TARGET_POS
        }
    },
    [CALCDATA_TABLE_ETC_RUNNING_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNNING_POS
        }
    },
    [CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNUP_MOVE_TIME
        }
    },
    [CALCDATA_TABLE_ETC_APS_IGNITION_CTRL] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_APS_IGNITION_CTRL
        }
    },
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNDOWN_POS
        }
    },
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_STARTUP_POS
        }
    },
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_IDLE_TARGET_POS
        }
    },
    [CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME
        }
    },
    [CALCDATA_TABLE_KNOCK_WINDOW_START] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START
        }
    },
    [CALCDATA_TABLE_KNOCK_WINDOW_END] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END
        }
    },
};

static const ecu_core_calcdata_step_t table_steps[] = {
    {
        .id = CALCDATA_TABLE_IAT_ALPHA_CHARGE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IAT_ALPHA_CHARGE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IAT_ALPHA_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IAT_ALPHA_MAF],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IAT_DIRECT_INFLUENCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IAT_DIRECT_INFLUENCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_VE_MAP,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_VE_MAP],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_VE_TPS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_VE_TPS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IGNITION_ADVANCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IGNITION_ADVANCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_AIR_TO_FUEL_RATIO,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_AIR_TO_FUEL_RATIO],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_INJECTION_PHASE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_INJECTION_PHASE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_INJECTION_PHASE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_INJECTION_PHASE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_COLD_INJ_CORR,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_COLD_INJ_CORR],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_COLD_INJ_TIME,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_COLD_INJ_TIME],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_TARGET_RPM,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_TARGET_RPM],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_STOPPED_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_STOPPED_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_RUNDOWN_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_RUNDOWN_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_STARTUP_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_STARTUP_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_IDLE_TARGET_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_IDLE_TARGET_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_RUNNING_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_RUNNING_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_ETC_APS_IGNITION_CTRL,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_ETC_APS_IGNITION_CTRL],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_KNOCK_WINDOW_START,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_KNOCK_WINDOW_START],
        .outputs_count = 1
    },
    {
        .id = CALCDATA_TABLE_KNOCK_WINDOW_END,
        .scope = CALCDATA_SCOPE_BANK,
        .configure = table_configure,
        .process = table_process,
        .outputs = &table_outputs[CALCDATA_TABLE_KNOCK_WINDOW_END],
        .outputs_count = 1
    },
};

const ecu_core_calcdata_node_t calcdata_node_tables = {
    .id = CALCDATA_NODE_TABLES,
    .steps = table_steps,
    .steps_count = ITEMSOF(table_steps)
};
