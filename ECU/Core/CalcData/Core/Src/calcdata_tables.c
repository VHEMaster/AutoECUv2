/*
 * calcdata_tables.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_tables.h"
#include "config_global.h"
#include "config_adaptation.h"
#include "interpolation.h"
#include "config_tables.h"

#define CALCDATA_AXES_MAX 96
#define CALCDATA_TABLE_BINDINGS_MAX ((CALCDATA_TABLE_COMMON_MAX + CALCDATA_TABLE_BANK_MAX) * ECU_BANK_MAX + \
    CALCDATA_TABLE_CYLINDER_MAX * ECU_CYLINDER_MAX)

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
    const float *data[CALCDATA_MULTIMAP_MAX];
    uint8_t size;
    bool idle_deviation_fallback;
}ecu_core_calcdata_table_definition_t;

typedef struct {
    ecu_core_runtime_value_ctx_t x;
    ecu_core_runtime_value_ctx_t y;
    ecu_core_runtime_value_ctx_t result;
    bool ready;
}ecu_core_calcdata_table_sample_t;

typedef struct {
    const ecu_core_calcdata_table_definition_t *definition;
    ecu_core_calcdata_table_sample_t *sample;
    const float *data;
    ecu_core_calcdata_axis_t *x;
    const ecu_config_adaptation_t *adaptation;
    ecu_adaptation_view_t correction;
    ecu_core_calcdata_axis_t *y;
}ecu_core_calcdata_table_t;

typedef struct {
    ecu_core_calcdata_table_definition_t common[CALCDATA_TABLE_COMMON_MAX];
    ecu_core_calcdata_table_definition_t banks[ECU_BANK_MAX][CALCDATA_TABLE_BANK_MAX];
    ecu_core_calcdata_table_definition_t cylinders[ECU_CYLINDER_MAX][CALCDATA_TABLE_CYLINDER_MAX];
    ecu_core_calcdata_table_sample_t samples[CALCDATA_TABLE_COMMON_MAX];
    ecu_core_calcdata_axis_t axes[CALCDATA_AXES_MAX];
    uint32_t axes_count;
    ecu_core_calcdata_table_t bindings[CALCDATA_TABLE_BINDINGS_MAX];
    uint32_t bindings_count;
    bool share_common;
    uint32_t multimap_count;
    ecu_config_calcdata_multimap_t requested_multimap;
    ecu_config_calcdata_multimap_t active_multimap;
}ecu_core_calcdata_tables_ctx_t;

static error_t table_common_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static error_t table_bank_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static error_t table_cylinder_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void table_process(ecu_core_ctx_t *ctx, const void *userdata);

static BSS_SECTION ecu_core_calcdata_tables_ctx_t tables_ctx;

#define CALCDATA_TABLE_BANK_OUTPUT(table_id, parameter_id, configure_func) \
    { \
        .id = table_id, \
        .scope = CALCDATA_SCOPE_BANK, \
        .configure = configure_func, \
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

#define CALCDATA_TABLE_STEP(table_id, parameter_id) \
    CALCDATA_TABLE_BANK_OUTPUT(table_id, parameter_id, table_common_configure)

#define CALCDATA_TABLE_BANK_STEP(table_id, parameter_id) \
    CALCDATA_TABLE_BANK_OUTPUT(table_id, parameter_id, table_bank_configure)

#define CALCDATA_TABLE_CYLINDER_STEP(table_id, parameter_id) \
    { \
        .id = table_id, \
        .scope = CALCDATA_SCOPE_CYLINDER, \
        .configure = table_cylinder_configure, \
        .process = table_process, \
        .outputs = (const ecu_core_calcdata_parameter_ref_t[]) { \
            [CALCDATA_TABLE_OUTPUT_VALUE] = { \
                .address = CALCDATA_ADDRESS_CYLINDER, \
                .cylinder = { \
                    .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER, \
                    .parameter = parameter_id \
                } \
            } \
        }, \
        .outputs_count = CALCDATA_TABLE_OUTPUT_MAX \
    }

static const ecu_core_calcdata_step_t common_steps[] = {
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
        ECU_CALCDATA_BANK_READ_PARAM_IGNITION_BASE_ADVANCE),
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

static const ecu_core_calcdata_node_t common_node = {
    .id = CALCDATA_TABLE_TYPE_COMMON,
    .steps = common_steps,
    .steps_count = ITEMSOF(common_steps)
};

static error_t table_common_get_node(const ecu_core_calcdata_node_t **node)
{
  RETURN_IF(node == NULL, E_PARAM);
  *node = &common_node;

  return E_OK;
}

static const ecu_core_calcdata_step_t bank_steps[] = {
    CALCDATA_TABLE_BANK_STEP(CALCDATA_TABLE_BANK_IGNITION_ADDITIVE,
        ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADDITIVE),
    CALCDATA_TABLE_BANK_STEP(CALCDATA_TABLE_BANK_FUEL_TRIM,
        ECU_CALCDATA_BANK_READ_PARAM_FUEL_TRIM),
};

static const ecu_core_calcdata_node_t bank_node = {
    .id = CALCDATA_TABLE_TYPE_BANK,
    .steps = bank_steps,
    .steps_count = ITEMSOF(bank_steps)
};

static error_t table_bank_get_node(const ecu_core_calcdata_node_t **node)
{
  RETURN_IF(node == NULL, E_PARAM);
  *node = &bank_node;

  return E_OK;
}

static const ecu_core_calcdata_step_t cylinder_steps[] = {
    CALCDATA_TABLE_CYLINDER_STEP(CALCDATA_TABLE_CYLINDER_IGNITION_ADDITIVE,
        ECU_CALCDATA_CYLINDER_READ_PARAM_IGNITION_BASE_ADVANCE_ADDITIVE),
    CALCDATA_TABLE_CYLINDER_STEP(CALCDATA_TABLE_CYLINDER_FUEL_TRIM,
        ECU_CALCDATA_CYLINDER_READ_PARAM_FUEL_TRIM),
};

static const ecu_core_calcdata_node_t cylinder_node = {
    .id = CALCDATA_TABLE_TYPE_CYLINDER,
    .steps = cylinder_steps,
    .steps_count = ITEMSOF(cylinder_steps)
};

static error_t table_cylinder_get_node(const ecu_core_calcdata_node_t **node)
{
  RETURN_IF(node == NULL, E_PARAM);
  *node = &cylinder_node;

  return E_OK;
}

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_TABLE_TYPE_COMMON] = table_common_get_node,
    [CALCDATA_TABLE_TYPE_BANK] = table_bank_get_node,
    [CALCDATA_TABLE_TYPE_CYLINDER] = table_cylinder_get_node,
};

static const ecu_core_calcdata_node_t calcdata_node_tables = {
    .id = CALCDATA_NODE_TABLES,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t core_calcdata_multimap_request(ecu_config_calcdata_multimap_t multimap)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)multimap > tables_ctx.multimap_count, err = E_PARAM);
    ATOMIC_STORE(tables_ctx.requested_multimap, multimap);
  } while(0);

  return err;
}

error_t core_calcdata_multimap_active(ecu_config_calcdata_multimap_t *multimap)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(multimap == NULL, err = E_PARAM);
    *multimap = ATOMIC_LOAD(tables_ctx.active_multimap);
  } while(0);

  return err;
}

uint32_t calcdata_tables_axes_count(void)
{
  return tables_ctx.axes_count;
}

void calcdata_tables_begin(void)
{
  ecu_config_calcdata_multimap_t next = ATOMIC_LOAD(tables_ctx.requested_multimap);

  if(next != ATOMIC_LOAD(tables_ctx.active_multimap)) {
    for(uint32_t i = 0; i < tables_ctx.bindings_count; i++) {
      tables_ctx.bindings[i].data = tables_ctx.bindings[i].definition->data[next];
      if(!tables_ctx.bindings[i].data) {
        tables_ctx.bindings[i].data = tables_ctx.bindings[i].definition->data[CALCDATA_MULTIMAP_BASE];
      }
    }
    ATOMIC_STORE(tables_ctx.active_multimap, next);
  }

  if(tables_ctx.share_common) {
    for(uint32_t i = 0; i < CALCDATA_TABLE_COMMON_MAX; i++) {
      tables_ctx.samples[i].ready = false;
    }
  }
  for(uint32_t i = 0; i < tables_ctx.axes_count; i++) {
    tables_ctx.axes[i].ready = false;
  }

}

static error_t table_definitions(const ecu_config_engine_calibration_t *cal,
    const ecu_config_calcdata_table_t *config, ecu_core_calcdata_table_definition_t *definitions, uint32_t count)
{
  const ecu_config_calcdata_table_t *base;
  ecu_core_calcdata_table_definition_t *definition;
  error_t err = E_OK;

  for(uint32_t i = 0; i < count; i++) {
    base = &config[i];
    definition = &definitions[i];
    definition->config = base;
    if(base->type == CALCDATA_OUTPUT_TYPE_NONE || base->type == CALCDATA_OUTPUT_TYPE_FAILSAFE) {
      continue;
    }
    BREAK_IF_ACTION(base->type != CALCDATA_OUTPUT_TYPE_1D && base->type != CALCDATA_OUTPUT_TYPE_2D, err = E_PARAM);
    BREAK_IF_ACTION((base->type == CALCDATA_OUTPUT_TYPE_1D) !=
        (base->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);
    err = ecu_calibration_tables_get_data(&cal->tables, base->table_index, &definition->size, &definition->data[CALCDATA_MULTIMAP_BASE]);
    BREAK_IF(err != E_OK);
  }

  return err;
}

static ecu_core_calcdata_table_definition_t *table_override(const ecu_config_calcdata_multimap_override_t *item)
{
  switch(item->type) {
    case CALCDATA_TABLE_TYPE_COMMON:
      RETURN_IF(item->instance || (uint32_t)item->common >= CALCDATA_TABLE_COMMON_MAX, NULL);
      return &tables_ctx.common[item->common];
    case CALCDATA_TABLE_TYPE_BANK:
      RETURN_IF(item->instance >= ECU_BANK_MAX || (uint32_t)item->bank >= CALCDATA_TABLE_BANK_MAX, NULL);
      return &tables_ctx.banks[item->instance][item->bank];
    case CALCDATA_TABLE_TYPE_CYLINDER:
      RETURN_IF(item->instance >= ECU_CYLINDER_MAX || (uint32_t)item->cylinder >= CALCDATA_TABLE_CYLINDER_MAX, NULL);
      return &tables_ctx.cylinders[item->instance][item->cylinder];
    default:
      return NULL;
  }
}

static error_t table_multimap(const ecu_config_tables_t *tables, const ecu_config_calcdata_multimap_config_t *multimap,
    ecu_config_calcdata_multimap_t map)
{
  uint8_t size;
  error_t err = E_OK;
  const ecu_config_calcdata_multimap_override_t *item;
  ecu_core_calcdata_table_definition_t *definition;

  do {
    BREAK_IF_ACTION(multimap->count > CALCDATA_MULTIMAP_OVERRIDES_MAX, err = E_OVERFLOW);
    for(uint32_t i = 0; i < multimap->count; i++) {
      item = &multimap->overrides[i];
      definition = table_override(item);
      BREAK_IF_ACTION(definition == NULL || definition->data[CALCDATA_MULTIMAP_BASE] == NULL, err = E_PARAM);
      BREAK_IF_ACTION(definition->data[map] != NULL, err = E_EXISTS);
      BREAK_IF_ACTION((definition->config->type == CALCDATA_OUTPUT_TYPE_1D) !=
          (item->table_index >= ECU_CONFIG_TABLE_1D_32_START), err = E_PARAM);

      err = ecu_calibration_tables_get_data(tables, item->table_index, &size, &definition->data[map]);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(size != definition->size, err = E_PARAM);
    }
  } while(0);

  return err;
}

error_t calcdata_tables_reset(const ecu_config_engine_calibration_t *cal, uint32_t banks_count)
{
  const ecu_config_calcdata_t *config = &cal->calcdata;
  const ecu_config_calcdata_table_t *table;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config->multimaps_count >= CALCDATA_MULTIMAP_MAX, err = E_OVERFLOW);
    for(uint32_t i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
      BREAK_IF_ACTION(config->setup.iat_model.sensors[i].alpha_blending.model >= CALCDATA_IAT_MODEL_MAX, err = E_PARAM);
    }
    BREAK_IF(err != E_OK);

    memset(&tables_ctx, 0, sizeof(tables_ctx));
    err = table_definitions(cal, config->tables.common, tables_ctx.common, CALCDATA_TABLE_COMMON_MAX);
    BREAK_IF(err != E_OK);
    for(uint32_t i = CALCDATA_TABLE_IDLE_REG_STEPPER_PID_RPM_P; i <= CALCDATA_TABLE_IDLE_IGN_ADV_PID_RPM_D; i++) {
      table = &config->tables.common[i];

      tables_ctx.common[i].idle_deviation_fallback = table->type == CALCDATA_OUTPUT_TYPE_1D &&
          table->axis_x.parameter.address == CALCDATA_ADDRESS_BANK &&
          table->axis_x.parameter.bank.parameter == ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION;
    }
    for(ecu_bank_t bank = 0; bank < ECU_BANK_MAX; bank++) {
      err = table_definitions(cal, config->tables.banks[bank], tables_ctx.banks[bank], CALCDATA_TABLE_BANK_MAX);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
    for(ecu_cylinder_t cy = 0; cy < ECU_CYLINDER_MAX; cy++) {
      err = table_definitions(cal, config->tables.cylinders[cy], tables_ctx.cylinders[cy], CALCDATA_TABLE_CYLINDER_MAX);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < config->multimaps_count; i++) {
      err = table_multimap(&cal->tables, &config->multimaps[i], i + 1);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    tables_ctx.share_common = banks_count > 1;
    tables_ctx.multimap_count = config->multimaps_count;
    ATOMIC_STORE(tables_ctx.active_multimap, CALCDATA_MULTIMAP_BASE);
    ATOMIC_STORE(tables_ctx.requested_multimap, CALCDATA_MULTIMAP_BASE);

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
    err = ecu_calibration_tables_get_data(&builder->ctx->calibration->tables, axis->table_index, &length, &points);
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

    err = ecu_calibration_tables_validate_axis(points, length);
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

static error_t table_bind(ecu_core_calcdata_builder_t *builder,
    const ecu_core_calcdata_table_definition_t *definition, ecu_core_calcdata_table_sample_t *sample)
{
  ecu_core_calcdata_table_t *table;
  const ecu_config_calcdata_table_t *config = definition->config;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(tables_ctx.bindings_count >= CALCDATA_TABLE_BINDINGS_MAX, err = E_OVERFLOW);
    table = &tables_ctx.bindings[tables_ctx.bindings_count++];
    builder->instance->userdata = table;
    table->definition = definition;
    table->data = definition->data[CALCDATA_MULTIMAP_BASE];
    BREAK_IF(table->data == NULL);

    table->sample = sample;
    err = table_axis(builder, &config->axis_x, definition->size, &table->x);
    BREAK_IF(err != E_OK);
    if(config->type == CALCDATA_OUTPUT_TYPE_2D) {
      err = table_axis(builder, &config->axis_y, definition->size, &table->y);
    }
  } while(0);

  return err;
}

static error_t table_common_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_common_t id = builder->instance->step->id;
  const ecu_config_adaptations_t *config = &ctx->calibration->calcdata.adaptations;
  const ecu_config_adaptation_t *binding;
  ecu_core_calcdata_table_t *table;
  ecu_config_engine_runtime_t *runtime;
  ecu_bank_t bank = builder->instance->location.bank;
  error_t err;

  do {
    BREAK_IF_ACTION(id >= CALCDATA_TABLE_COMMON_MAX || bank >= ECU_BANK_MAX, err = E_PARAM);
    err = table_bind(builder, &tables_ctx.common[id], tables_ctx.share_common ? &tables_ctx.samples[id] : NULL);
    BREAK_IF(err != E_OK);
    table = (ecu_core_calcdata_table_t *)builder->instance->userdata;
    table->adaptation = NULL;
    BREAK_IF(table->data == NULL);
    for(uint32_t i = 0; i < CALCDATA_ADAPTATION_BANK_MAX; i++) {
      binding = &config->bank[i][bank];
      if(binding->base != id || binding->type == CALCDATA_CALIBRATION_TYPE_NONE ||
          binding->calibration_table_index == ECU_CONFIG_CALIBRATION_TABLE_NONE) {
        continue;
      }
      BREAK_IF_ACTION(table->adaptation != NULL, err = E_EXISTS);
      err = ecu_config_global_get_engine_runtime_config(&runtime);
      BREAK_IF(err != E_OK);
      err = ecu_adaptation_get(&runtime->corrections, binding->calibration_table_index, &table->correction);
      BREAK_IF(err != E_OK);
      BREAK_IF_ACTION(binding->inherit_axes && (!table->y || table->correction.size != table->definition->size), err = E_PARAM);
      if(!table->y) {
        ecu_core_calcdata_dependency_t input = {
            .parameter = {
                .address = CALCDATA_ADDRESS_BANK,
                .bank = {
                    .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                    .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
                }
            },
            .time = CALCDATA_DEPENDENCY_CURRENT
        };

        err = calcdata_builder_input(builder, &input);
        BREAK_IF(err != E_OK);
        input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_MASS_AIR_FLOW;
        err = calcdata_builder_input(builder, &input);
        BREAK_IF(err != E_OK);
      }
      table->adaptation = binding;
      // A shared source and base map can have different corrections for each bank.
      table->sample = NULL;
    }
  } while(0);

  return err;
}

static error_t table_bank_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_bank_t id = builder->instance->step->id;
  ecu_bank_t bank = builder->instance->location.bank;

  RETURN_IF(id >= CALCDATA_TABLE_BANK_MAX || bank >= ECU_BANK_MAX, E_PARAM);

  return table_bind(builder, &tables_ctx.banks[bank][id], NULL);
}

static error_t table_cylinder_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_config_calcdata_table_cylinder_t id = builder->instance->step->id;
  ecu_cylinder_t cy = builder->instance->location.cylinder;

  RETURN_IF(id >= CALCDATA_TABLE_CYLINDER_MAX || cy >= ECU_CYLINDER_MAX, E_PARAM);

  return table_bind(builder, &tables_ctx.cylinders[cy][id], NULL);
}

STATIC_INLINE void table_prepare_axis(ecu_core_calcdata_axis_t *axis, float value)
{
  if(!axis->ready) {
    axis->interpolation = math_interpolate_input(value, axis->points, axis->size);
    axis->ready = true;
  }
}

static float table_adapted_value(const ecu_core_calcdata_table_t *table)
{
  const ecu_config_adaptation_t *binding = table->adaptation;
  const sMathInterpolateInput *x = &table->x->interpolation;
  const sMathInterpolateInput *y = &table->y->interpolation;
  bool limit = table->definition->config->interpolation_limit;
  bool multiply = binding->type == CALCDATA_CALIBRATION_TYPE_MULTIPLICATIVE;
  uint32_t size = table->x->size;
  float nodes[2][2];
  sMathInterpolateInput local_x = { .indexes = {0, 1}, .mult = x->mult };
  sMathInterpolateInput local_y = { .indexes = {0, 1}, .mult = y->mult };

  if(!binding->inherit_axes) {
    float base = math_interpolate_2d_ex(x, y, size, (const float (*)[size])table->data, limit);
    float correction = ecu_adaptation_lookup(binding, &table->correction, table->x->source->value, table->y->source->value);

    return multiply ? base * (1.0f + correction) : base + correction;
  }

  // Correct each node before interpolation so folding the map preserves off-grid samples.
  for(uint32_t j = 0; j < 2; j++) {
    for(uint32_t i = 0; i < 2; i++) {
      uint32_t cell = y->indexes[j] * size + x->indexes[i];
      float base = table->data[cell];
      float correction = table->correction.value[cell];

      nodes[j][i] = multiply ? base * (1.0f + correction) : base + correction;
    }
  }

  return math_interpolate_2d_ex(&local_x, &local_y, 2, nodes, limit);
}

static void table_process(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_calcdata_table_t *table = step->userdata;
  const ecu_config_calcdata_table_t *config = table->definition->config;
  ecu_core_calcdata_table_sample_t *sample = table->sample;
  ecu_core_runtime_value_ctx_t result = config->failsafe;
  uint32_t size;

  if(sample && sample->ready && ecu_value_equals(&sample->x, table->x->source) &&
      (!table->y || ecu_value_equals(&sample->y, table->y->source))) {
    calcdata_step_publish(ctx, step, CALCDATA_TABLE_OUTPUT_VALUE, sample->result);
    return;
  }

  if(config->type == CALCDATA_OUTPUT_TYPE_NONE) {
    result.valid = false;
  }

  if(table->x && (table->x->source->valid || table->definition->idle_deviation_fallback) &&
      (!table->y || table->y->source->valid)) {
    // Use the on-target gains without changing the published RPM ratio.
    table_prepare_axis(table->x, ecu_get_value_safe(table->x->source, 1.0f));
    if(table->y) {
      size = table->x->size;

      table_prepare_axis(table->y, table->y->source->value);
      if(table->adaptation) {
        result.value = table_adapted_value(table);
      } else {
        result.value = math_interpolate_2d_ex(&table->x->interpolation, &table->y->interpolation,
            size, (const float (*)[size])table->data, config->interpolation_limit);
      }
    } else {
      result.value = math_interpolate_1d_ex(&table->x->interpolation, table->data, config->interpolation_limit);
      if(table->adaptation) {
        const ecu_core_runtime_value_ctx_t *rpm = step->inputs[step->inputs_count - 2u].value;
        const ecu_core_runtime_value_ctx_t *maf = step->inputs[step->inputs_count - 1u].value;

        if(rpm->valid && maf->valid) {
          result.value += ecu_adaptation_lookup(table->adaptation, &table->correction, rpm->value, maf->value);
        }
      }
    }
    result.valid = true;
  }

  // Cache only the internal result. Source selection is independent for each bank.
  if(sample) {
    sample->x = *table->x->source;
    if(table->y) {
      sample->y = *table->y->source;
    }
    sample->result = result;
    sample->ready = true;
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
