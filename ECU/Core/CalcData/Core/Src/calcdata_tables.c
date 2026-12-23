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

typedef enum {
  CALCDATA_TABLE_OUTPUT_VALUE = 0,

  CALCDATA_TABLE_OUTPUT_MAX
}ecu_core_calcdata_table_output_t;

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

typedef struct {
    const ecu_config_calcdata_table_t *definitions;
    ecu_core_calcdata_axis_t axes[CALCDATA_AXES_MAX];
    uint32_t axes_count;
    ecu_core_calcdata_table_t bindings[CALCDATA_TABLE_MAX][ECU_BANK_MAX];
    uint8_t table_sizes[CALCDATA_TABLE_MAX];

    // Map changes only replace data pointers. Axis bindings and graph edges stay fixed.
    const float *multimap_data[CALCDATA_MULTIMAP_MAX][CALCDATA_TABLE_MAX];
    uint32_t multimap_count;
    ecu_config_calcdata_multimap_t requested_multimap;
    ecu_config_calcdata_multimap_t active_multimap;
}ecu_core_calcdata_tables_ctx_t;

static error_t table_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void table_process(ecu_core_ctx_t *ctx, const void *userdata);

static BSS_SECTION ecu_core_calcdata_tables_ctx_t tables_ctx;

#define CALCDATA_TABLE_STEP(table_id, parameter_id) \
    { \
        .id = table_id, \
        .scope = CALCDATA_SCOPE_BANK, \
        .configure = table_configure, \
        .process = table_process, \
        .outputs = (const ecu_core_calcdata_parameter_ref_t[]) { \
            [CALCDATA_TABLE_OUTPUT_VALUE] = { \
                .address = CALCDATA_ADDRESS_BANK, \
                .bank = { \
                    .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK, \
                    .parameter = parameter_id \
                } \
            } \
        }, \
        .outputs_count = CALCDATA_TABLE_OUTPUT_MAX \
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

error_t core_calcdata_multimap_request(ecu_config_calcdata_multimap_t multimap)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)multimap > tables_ctx.multimap_count, err = E_PARAM);
    __atomic_store_n(&tables_ctx.requested_multimap, multimap, __ATOMIC_RELEASE);
  } while(0);

  return err;
}

error_t core_calcdata_multimap_active(ecu_config_calcdata_multimap_t *multimap)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(multimap == NULL, err = E_PARAM);
    *multimap = __atomic_load_n(&tables_ctx.active_multimap, __ATOMIC_ACQUIRE);
  } while(0);

  return err;
}

uint32_t calcdata_tables_axes_count(void)
{
  return tables_ctx.axes_count;
}

void calcdata_tables_begin(void)
{
  ecu_config_calcdata_multimap_t next = __atomic_load_n(&tables_ctx.requested_multimap, __ATOMIC_ACQUIRE);

  if(next != __atomic_load_n(&tables_ctx.active_multimap, __ATOMIC_ACQUIRE)) {
    for(uint32_t i = 0; i < CALCDATA_TABLE_MAX; i++) {
      for(ecu_bank_t bank = 0; bank < ECU_BANK_MAX; bank++) {
        tables_ctx.bindings[i][bank].data = tables_ctx.multimap_data[next][i];
      }
    }
    __atomic_store_n(&tables_ctx.active_multimap, next, __ATOMIC_RELEASE);
  }

  for(uint32_t i = 0; i < tables_ctx.axes_count; i++) {
    tables_ctx.axes[i].ready = false;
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

static error_t table_multimap(const ecu_config_tables_t *tables, const ecu_config_calcdata_multimap_config_t *multimap,
    const float **data)
{
  uint8_t size;
  error_t err = E_OK;
  const ecu_config_calcdata_multimap_override_t *item;
  uint32_t id;

  do {
    BREAK_IF_ACTION(multimap->count > CALCDATA_MULTIMAP_OVERRIDES_MAX, err = E_OVERFLOW);

    memcpy(data, tables_ctx.multimap_data[CALCDATA_MULTIMAP_BASE], sizeof(tables_ctx.multimap_data[CALCDATA_MULTIMAP_BASE]));
    for(uint32_t i = 0; i < multimap->count; i++) {
      item = &multimap->overrides[i];
      id = item->table;

      BREAK_IF_ACTION(id >= CALCDATA_TABLE_MAX || data[id] == NULL, err = E_PARAM);

      for(uint32_t j = 0; j < i; j++) {
        BREAK_IF_ACTION(multimap->overrides[j].table == id, err = E_EXISTS);
      }
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION((tables_ctx.definitions[id].type == CALCDATA_OUTPUT_TYPE_1D) !=
          (item->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);

      err = table_data(tables, item->table_index, &size, &data[id]);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(size != tables_ctx.table_sizes[id], err = E_PARAM);

    }

  } while(0);

  return err;
}

error_t calcdata_tables_reset(const ecu_config_engine_calibration_t *cal)
{
  const ecu_config_calcdata_t *config = &cal->calcdata;
  error_t err = E_OK;
  const ecu_config_calcdata_table_t *base;

  do {
    BREAK_IF_ACTION(config->multimaps_count >= CALCDATA_MULTIMAP_MAX, err = E_OVERFLOW);
    for(uint32_t i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
      BREAK_IF_ACTION(config->setup.iat_model.sensors[i].alpha_blending.model >= CALCDATA_IAT_MODEL_MAX, err = E_PARAM);
    }
    BREAK_IF(err != E_OK);

    tables_ctx.definitions = config->tables;
    for(uint32_t i = 0; i < CALCDATA_TABLE_MAX; i++) {
      base = &tables_ctx.definitions[i];

      tables_ctx.multimap_data[CALCDATA_MULTIMAP_BASE][i] = NULL;
      if(base->type == CALCDATA_OUTPUT_TYPE_NONE || base->type == CALCDATA_OUTPUT_TYPE_FAILSAFE) {
        continue;
      }
      BREAK_IF_ACTION(base->type != CALCDATA_OUTPUT_TYPE_1D && base->type != CALCDATA_OUTPUT_TYPE_2D, err = E_PARAM);
      BREAK_IF_ACTION((base->type == CALCDATA_OUTPUT_TYPE_1D) !=
          (base->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);
      err = table_data(&cal->tables, base->table_index, &tables_ctx.table_sizes[i], &tables_ctx.multimap_data[CALCDATA_MULTIMAP_BASE][i]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < config->multimaps_count; i++) {
      err = table_multimap(&cal->tables, &config->multimaps[i], tables_ctx.multimap_data[i + 1]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    tables_ctx.axes_count = 0;
    memset(tables_ctx.bindings, 0, sizeof(tables_ctx.bindings));
    tables_ctx.multimap_count = config->multimaps_count;
    __atomic_store_n(&tables_ctx.active_multimap, CALCDATA_MULTIMAP_BASE, __ATOMIC_RELEASE);
    __atomic_store_n(&tables_ctx.requested_multimap, CALCDATA_MULTIMAP_BASE, __ATOMIC_RELEASE);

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

  do {
    BREAK_IF_ACTION(axis->table_index < ECU_CONFIG_TABLE_1D_32_START, err = E_PARAM);
    err = table_data(&builder->ctx->calibration->tables, axis->table_index, &length, &points);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(size != length, err = E_PARAM);
    err = calcdata_builder_input(builder, &dependency);
    BREAK_IF(err != E_OK);

    source = builder->instance->inputs[builder->instance->inputs_count - 1].value;
    *result = NULL;
    for(uint32_t i = 0; i < tables_ctx.axes_count; i++) {
      if(tables_ctx.axes[i].source == source && tables_ctx.axes[i].points == points) {
        *result = &tables_ctx.axes[i];
        break;
      }
    }
    BREAK_IF(*result != NULL);

    for(uint32_t i = 1; i < length; i++) {
      BREAK_IF_ACTION(!(points[i] > points[i - 1]), err = E_BADVALUE);
    }
    BREAK_IF(err != E_OK);
    if(tables_ctx.axes_count >= CALCDATA_AXES_MAX) {
      builder->scheduler->diagnostic.required = tables_ctx.axes_count + 1;
      builder->scheduler->diagnostic.capacity = CALCDATA_AXES_MAX;
      err = E_OVERFLOW;
      break;
    }
    *result = &tables_ctx.axes[tables_ctx.axes_count++];
    (*result)->source = source;
    (*result)->points = points;
    (*result)->size = size;
  } while(0);

  return err;
}

static error_t table_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_id_t id = builder->instance->step->id;
  ecu_core_calcdata_table_t *table = &tables_ctx.bindings[id][builder->instance->location.bank];
  const ecu_config_calcdata_table_t *config = &tables_ctx.definitions[id];
  error_t err = E_OK;

  do {
    builder->instance->userdata = table;
    table->config = config;
    table->data = tables_ctx.multimap_data[CALCDATA_MULTIMAP_BASE][id];
    BREAK_IF(table->data == NULL);

    err = table_axis(builder, &config->axis_x, tables_ctx.table_sizes[id], &table->x);
    BREAK_IF(err != E_OK);
    if(config->type == CALCDATA_OUTPUT_TYPE_2D) {
      err = table_axis(builder, &config->axis_y, tables_ctx.table_sizes[id], &table->y);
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
  calcdata_step_publish(ctx, step, CALCDATA_TABLE_OUTPUT_VALUE, result);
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
