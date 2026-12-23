/*
 * calcdata_tables.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_tables.h"
#include "config_global.h"
#include "interpolation.h"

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

static error_t table_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void table_process(ecu_core_ctx_t *ctx, const void *userdata);

#define CALCDATA_AXES_MAX 96

static BSS_SECTION ecu_core_calcdata_axis_t axes[CALCDATA_AXES_MAX];
static BSS_SECTION ecu_core_calcdata_table_t bindings[CALCDATA_TABLE_MAX][ECU_BANK_MAX];
static const ecu_config_calcdata_table_t *definitions;
static uint32_t axes_count;
static BSS_SECTION uint8_t table_sizes[CALCDATA_TABLE_MAX];

// A map contains only data pointers. Axis bindings and graph edges are immutable.
static BSS_SECTION const float *map_data[CALCDATA_MAPS_MAX + 1][CALCDATA_TABLE_MAX];
static uint32_t map_count;
static uint32_t requested_map;
static uint32_t active_map;

#define CALCDATA_TABLE_STEP(table_id, parameter_id) \
    { \
        .id = table_id, \
        .scope = CALCDATA_SCOPE_BANK, \
        .configure = table_configure, \
        .process = table_process, \
        .outputs = (const ecu_core_calcdata_parameter_ref_t[]) { \
            { \
                .address = CALCDATA_ADDRESS_BANK, \
                .bank = { \
                    .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK, \
                    .parameter = parameter_id \
                } \
            } \
        }, \
        .outputs_count = 1 \
    }

static const ecu_core_calcdata_step_t table_steps[] = {
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IAT_ALPHA_CHARGE,
        ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_CHARGE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IAT_ALPHA_MAF,
        ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_MAF),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IAT_DIRECT_INFLUENCE,
        ECU_CALCDATA_BANK_READ_PARAM_IAT_DIRECT_INFLUENCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_VE_MAP,
        ECU_CALCDATA_BANK_READ_PARAM_VE_MAP),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_VE_TPS,
        ECU_CALCDATA_BANK_READ_PARAM_VE_TPS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IGNITION_ADVANCE,
        ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_AIR_TO_FUEL_RATIO,
        ECU_CALCDATA_BANK_READ_PARAM_AIR_TO_FUEL_RATIO),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_INJECTION_PHASE,
        ECU_CALCDATA_BANK_READ_PARAM_INJECTION_PHASE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_IGNITION_ADVANCE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_IGNITION_ADVANCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_INJECTION_PHASE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_INJECTION_PHASE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_POS_INJ_INFLUENCE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_POS_INJ_INFLUENCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_LARGE_INJ_CHARGE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_LARGE_INJ_CHARGE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_SMALL_INJ_CHARGE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_RUNUP_INJ_DURATION,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_INJ_DURATION),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_RUNUP_IGN_DURATION,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_DURATION),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_RUNUP_IGN_ADVANCE,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_ADVANCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_COLD_INJ_CORR,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_CORR),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_COLD_INJ_TIME,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_TIME),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STARTUP_ECON_BYPASS_TIME,
        ECU_CALCDATA_BANK_READ_PARAM_STARTUP_ECON_BYPASS_TIME),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_WARMUP_IDLE_INJ_CORR,
        ECU_CALCDATA_BANK_READ_PARAM_WARMUP_IDLE_INJ_CORR),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_RPM_THR_FLAG_L,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_L),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_RPM_THR_FLAG_H,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_H),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_TARGET_RPM,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_TARGET_IGNITION_ADVANCE,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_TARGET_MASS_AIR_FLOW,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_INITIAL_IGNITION_ADVANCE,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_INITIAL_IGNITION_ADVANCE),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_TPS_IGNITION_CTRL,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_TPS_IGNITION_CTRL),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_P),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_I,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_I),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_D,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_RPM_D),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_P,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_P),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_I,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_I),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_STEPPER_PID_MAF_D,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_STEPPER_PID_MAF_D),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_P,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_P),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_I,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_I),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_RPM_D,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_RPM_D),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_P,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_P),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_I,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_I),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_REG_ETC_PID_MAF_D,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_REG_ETC_PID_MAF_D),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_P,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_P),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_I,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_I),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D,
        ECU_CALCDATA_BANK_READ_PARAM_IDLE_IGN_ADV_PID_RPM_D),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_STOPPED_POS,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_STOPPED_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_RUNDOWN_POS,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNDOWN_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_STARTUP_POS,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_IDLE_TARGET_POS,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_IDLE_TARGET_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_RUNNING_POS,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNNING_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_RUNUP_MOVE_TIME,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNUP_MOVE_TIME),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_ETC_APS_IGNITION_CTRL,
        ECU_CALCDATA_BANK_READ_PARAM_ETC_APS_IGNITION_CTRL),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNDOWN_POS,
        ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNDOWN_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STEPPER_IDLEVALVE_STARTUP_POS,
        ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_STARTUP_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STEPPER_IDLEVALVE_IDLE_TARGET_POS,
        ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_IDLE_TARGET_POS),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME,
        ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_KNOCK_WINDOW_START,
        ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START),
    CALCDATA_TABLE_STEP(CALCDATA_TABLE_KNOCK_WINDOW_END,
        ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END),
};

static const ecu_core_calcdata_node_t calcdata_node_tables = {
    .id = CALCDATA_NODE_TABLES,
    .steps = table_steps,
    .steps_count = ITEMSOF(table_steps)
};

error_t core_calcdata_map_request(uint32_t map)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(map > map_count, err = E_PARAM);
    __atomic_store_n(&requested_map, map, __ATOMIC_RELEASE);
  } while(0);

  return err;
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
  uint32_t i;
  ecu_bank_t bank;

  if(next != core_calcdata_map_active()) {
    for(i = 0; i < CALCDATA_TABLE_MAX; i++) {
      for(bank = 0; bank < ECU_BANK_MAX; bank++) {
        bindings[i][bank].data = map_data[next][i];
      }
    }
    __atomic_store_n(&active_map, next, __ATOMIC_RELEASE);
  }
  for(i = 0; i < axes_count; i++) {
    axes[i].ready = false;
  }
}

static error_t table_data(const ecu_config_tables_t *tables, ecu_config_tables_table_index_t index,
    uint8_t *size, const float **data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)index >= ECU_CONFIG_TABLE_MAX, err = E_PARAM);

    if(index < ECU_CONFIG_TABLE_2D_32X32_END) {
      *size = 32;
      *data = (const float *)&tables->tables_2d_32x32[index - ECU_CONFIG_TABLE_2D_32X32_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_2D_16X16_END) {
      *size = 16;
      *data = (const float *)&tables->tables_2d_16x16[index - ECU_CONFIG_TABLE_2D_16X16_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_2D_8X8_END) {
      *size = 8;
      *data = (const float *)&tables->tables_2d_8x8[index - ECU_CONFIG_TABLE_2D_8X8_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_32_END) {
      *size = 32;
      *data = (const float *)&tables->tables_1d_32[index - ECU_CONFIG_TABLE_1D_32_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_16_END) {
      *size = 16;
      *data = (const float *)&tables->tables_1d_16[index - ECU_CONFIG_TABLE_1D_16_START];
      break;
    }
    if(index < ECU_CONFIG_TABLE_1D_8_END) {
      *size = 8;
      *data = (const float *)&tables->tables_1d_8[index - ECU_CONFIG_TABLE_1D_8_START];
      break;
    }
    err = E_PARAM;
  } while(0);

  return err;
}

static error_t table_map(const ecu_config_tables_t *tables, const ecu_config_calcdata_map_t *map,
    const float **data)
{
  uint8_t size;
  error_t err = E_OK;
  uint32_t i;
  const ecu_config_calcdata_map_override_t *item;
  uint32_t id;
  uint32_t j;

  do {
    BREAK_IF_ACTION(map->count > CALCDATA_MAP_OVERRIDES_MAX, err = E_OVERFLOW);

    memcpy(data, map_data[0], sizeof(map_data[0]));
    for(i = 0; i < map->count; i++) {
      item = &map->overrides[i];
      id = item->table;

      BREAK_IF_ACTION(id >= CALCDATA_TABLE_MAX || data[id] == NULL, err = E_PARAM);
      for(j = 0; j < i; j++) {
        BREAK_IF_ACTION(map->overrides[j].table == id, err = E_EXISTS);
      }
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION((definitions[id].type == CALCDATA_OUTPUT_TYPE_1D) !=
          (item->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);

      err = table_data(tables, item->table_index, &size, &data[id]);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(size != table_sizes[id], err = E_PARAM);
    }
  } while(0);

  return err;
}

error_t calcdata_tables_reset(const ecu_config_engine_calibration_t *cal)
{
  const ecu_config_calcdata_t *config = &cal->calcdata;
  error_t err = E_OK;
  uint32_t i;
  const ecu_config_calcdata_table_t *base;

  do {
    BREAK_IF_ACTION(config->maps_count > CALCDATA_MAPS_MAX, err = E_OVERFLOW);
    for(i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
      BREAK_IF_ACTION(config->setup.iat_model.sensors[i].alpha_blending.model >= CALCDATA_IAT_MODEL_MAX, err = E_PARAM);
    }
    BREAK_IF(err != E_OK);

    definitions = config->tables;
    for(i = 0; i < CALCDATA_TABLE_MAX; i++) {
      base = &definitions[i];

      map_data[0][i] = NULL;
      if(base->type == CALCDATA_OUTPUT_TYPE_NONE || base->type == CALCDATA_OUTPUT_TYPE_FAILSAFE) {
        continue;
      }
      BREAK_IF_ACTION(base->type != CALCDATA_OUTPUT_TYPE_1D && base->type != CALCDATA_OUTPUT_TYPE_2D, err = E_PARAM);
      BREAK_IF_ACTION((base->type == CALCDATA_OUTPUT_TYPE_1D) !=
          (base->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);
      err = table_data(&cal->tables, base->table_index, &table_sizes[i], &map_data[0][i]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(i = 0; i < config->maps_count; i++) {
      err = table_map(&cal->tables, &config->maps[i], map_data[i + 1]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    axes_count = 0;
    memset(bindings, 0, sizeof(bindings));
    map_count = config->maps_count;
    __atomic_store_n(&active_map, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&requested_map, 0, __ATOMIC_RELEASE);
  } while(0);

  return err;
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
  uint8_t length;
  error_t err = E_OK;
  uint32_t i;

  do {
    BREAK_IF_ACTION(axis->table_index < ECU_CONFIG_TABLE_1D_32_START, err = E_PARAM);
    err = table_data(&builder->ctx->calibration->tables, axis->table_index, &length, &points);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(size != length, err = E_PARAM);
    err = calcdata_builder_input(builder, &dependency);
    BREAK_IF(err != E_OK);

    source = builder->instance->inputs[builder->instance->inputs_count - 1].value;
    *result = NULL;
    for(i = 0; i < axes_count; i++) {
      if(axes[i].source == source && axes[i].points == points) {
        *result = &axes[i];
        break;
      }
    }
    BREAK_IF(*result != NULL);

    for(i = 1; i < length; i++) {
      BREAK_IF_ACTION(!(points[i] > points[i - 1]), err = E_BADVALUE);
    }
    BREAK_IF(err != E_OK);
    if(axes_count >= CALCDATA_AXES_MAX) {
      builder->scheduler->diagnostic.required = axes_count + 1;
      builder->scheduler->diagnostic.capacity = CALCDATA_AXES_MAX;
      err = E_OVERFLOW;
      break;
    }
    *result = &axes[axes_count++];
    (*result)->source = source;
    (*result)->points = points;
    (*result)->size = size;
  } while(0);

  return err;
}

static error_t table_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_id_t id = builder->instance->step->id;
  ecu_core_calcdata_table_t *table = &bindings[id][builder->instance->location.bank];
  const ecu_config_calcdata_table_t *config = &definitions[id];
  error_t err = E_OK;

  do {
    builder->instance->userdata = table;
    table->config = config;
    table->data = map_data[0][id];
    BREAK_IF(table->data == NULL);

    err = table_axis(builder, &config->axis_x, table_sizes[id], &table->x);
    BREAK_IF(err != E_OK);
    if(config->type == CALCDATA_OUTPUT_TYPE_2D) {
      err = table_axis(builder, &config->axis_y, table_sizes[id], &table->y);
    }
  } while(0);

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
  uint32_t size;

  if(table->x && table->x->source->valid && (!table->y || table->y->source->valid)) {
    table_prepare_axis(table->x);
    if(table->y) {
      size = table->x->size;

      table_prepare_axis(table->y);
      result.value = math_interpolate_2d_ex(&table->x->interpolation, &table->y->interpolation,
          size, (const float (*)[size])table->data, config->interpolation_limit);
    } else {
      result.value = math_interpolate_1d_ex(&table->x->interpolation, table->data, config->interpolation_limit);
    }
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

error_t calcdata_tables_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_tables;
  } while(0);

  return err;
}
