/*
 * calcdata_inputs_sensors.c
 *
 *  Created on: Jun 6, 2025
 *      Author: VHEMaster
 */

#include "calcdata_inputs_sensors.h"
#include "config_pressure.h"
#include "config_temperature.h"
#include "config_global.h"

#include "math_fast.h"

static void core_calcdata_inputs_process_sensors_global(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked(ecu_core_ctx_t *ctx, ecu_bank_t bank);

static void core_calcdata_inputs_process_sensors_global_aps(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_ckp(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_ect(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_ops(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_ots(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_vss(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_global_bps(ecu_core_ctx_t *ctx, ecu_bank_t bank);

static void core_calcdata_inputs_process_sensors_banked_cmp(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked_egt(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked_iat(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked_maf(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked_map(ecu_core_ctx_t *ctx, ecu_bank_t bank);
static void core_calcdata_inputs_process_sensors_banked_tps(ecu_core_ctx_t *ctx, ecu_bank_t bank);

static void core_calcdata_inputs_process_sensors_banked_fps(ecu_core_ctx_t *ctx, ecu_bank_t bank);

static void core_calcdata_inputs_process_sensors_banked_fts(ecu_core_ctx_t *ctx, ecu_bank_t bank);

void core_calcdata_inputs_sensors_process(ecu_core_ctx_t *ctx)
{
  const uint32_t banks_count = ctx->runtime.global.banks_count;

  for(ecu_bank_t bank = 0; bank < banks_count; bank++) {
    core_calcdata_inputs_process_sensors_global(ctx, bank);
    core_calcdata_inputs_process_sensors_banked(ctx, bank);
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  core_calcdata_inputs_process_sensors_global_aps(ctx, bank);
  core_calcdata_inputs_process_sensors_global_ckp(ctx, bank);
  core_calcdata_inputs_process_sensors_global_ect(ctx, bank);
  core_calcdata_inputs_process_sensors_global_ops(ctx, bank);
  core_calcdata_inputs_process_sensors_global_ots(ctx, bank);
  core_calcdata_inputs_process_sensors_global_vss(ctx, bank);
  core_calcdata_inputs_process_sensors_global_bps(ctx, bank);
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  core_calcdata_inputs_process_sensors_banked_cmp(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_egt(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_iat(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_maf(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_map(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_tps(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_fts(ctx, bank);
  core_calcdata_inputs_process_sensors_banked_fps(ctx, bank);
}

STATIC_INLINE bool core_calcdata_inputs_sensor_is_trusted(const ecu_core_runtime_value_ctx_t *src_read,
    const ecu_core_runtime_value_ctx_t *src_trusted)
{
  return src_read->valid && src_trusted->valid && src_trusted->value == ECU_RUNTIME_PARAMETER_TRUE;
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_aps(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_APS_ACCELERATOR;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_APS_PEDAL_POSITION;

  src = ctx->runtime.banked.raw.global.sensors_aps[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_APS_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_ckp(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_CKP_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_CKP_RPM;

  src = ctx->runtime.banked.raw.global.sensors_ckp[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_CKP_READ_PARAM_RPM];
    *dest_ptr = *src_read;
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_ect(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;
  ecu_core_runtime_value_ctx_t dest_value;
  uint32_t value_count;

  ecu_config_io_instance_t instances_count = ECU_CONFIG_IO_ECT_MAX;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_ECT_TEMPERATURE;
  ecu_config_calcdata_setup_ect_calc_model_t calc_model = ctx->calibration->calcdata.setup.ect_model.calc_model;
  float rms_min = ctx->calibration->calcdata.setup.ect_model.rms_min;
  float tempval;

  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  memset(&dest_value, 0, sizeof(dest_value));
  value_count = 0;

  for(ecu_config_io_ect_t instance = 0; instance < instances_count; instance++) {
    src = ctx->runtime.banked.raw.global.sensors_ect[instance];
    if(src != NULL) {
      src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED];
      src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE];
      if(core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted)) {
        dest_value.valid = true;
        if(calc_model == CALCDATA_ECT_CALC_MODEL_MAXIMAL) {
          if(dest_value.value > src_read->value || value_count == 0) {
            dest_value.value = src_read->value;
          }
        } else if(calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
          dest_value.value += src_read->value;
        } else if(calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
          tempval = src_read->value - rms_min;
          if(tempval > 0.0f) {
            dest_value.value += tempval * tempval;
          }
        }
        value_count++;
      }
    }
  }

  if(value_count) {
    if(calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
      dest_value.value /= value_count;
    } else if(calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
      dest_value.value /= value_count;
      dest_value.value = fast_sqrt(dest_value.value);
      dest_value.value += rms_min;
    }
  }
  *dest_ptr = dest_value;
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_ops(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_OPS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_OPS_PRESSURE;

  src = ctx->runtime.banked.raw.global.sensors_ops[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_ots(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_OTS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_OTS_TEMPERATURE;

  src = ctx->runtime.banked.raw.global.sensors_ots[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_vss(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_VSS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_VSS_SPEED;

  src = ctx->runtime.banked.raw.global.sensors_vss[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_VSS_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_VSS_READ_PARAM_SPEED];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_global_bps(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_BPS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_BPS_PRESSURE;

  src = ctx->runtime.banked.raw.global.sensors_bps[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_cmp(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t **src_array;
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;
  ecu_config_calcdata_relation_input_source_index_t dest_index;

  ecu_config_io_instance_t instance;

  src_array = ctx->runtime.banked.raw.banks[bank].sensors_cmp;

  instance = ECU_CONFIG_IO_CMP_SOHC;
  src = src_array[instance];
  if(src != NULL) {
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_CMP_READ_PARAM_CAMSHAFT_REL_POSITION];
    for(dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_CMP_IN_CAMSGAFT_REL_POSITION;
        dest_index <= CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_CMP_EX_CAMSGAFT_REL_POSITION; dest_index++) {
      dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
      *dest_ptr = *src_read;
    }
  } else {
    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_CMP_IN_CAMSGAFT_REL_POSITION;
    dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
    instance = ECU_CONFIG_IO_CMP_DOHC_INTAKE;
    src = src_array[instance];
    if(src != NULL) {
      src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_CMP_READ_PARAM_CAMSHAFT_REL_POSITION];
      *dest_ptr = *src_read;
    } else {
      memset(dest_ptr, 0, sizeof(*dest_ptr));
    }

    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_CMP_EX_CAMSGAFT_REL_POSITION;
    dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
    instance = ECU_CONFIG_IO_CMP_DOHC_EXHAUST;
    src = src_array[instance];
    if(src != NULL) {
      src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_CMP_READ_PARAM_CAMSHAFT_REL_POSITION];
      *dest_ptr = *src_read;
    } else {
      memset(dest_ptr, 0, sizeof(*dest_ptr));
    }

  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_egt(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_EGT_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_EGT_TEMPERATURE;

  src = ctx->runtime.banked.raw.banks[bank].sensors_egt[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;

  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_EGT_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_EGT_READ_PARAM_TEMPERATURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_iat(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;
  ecu_config_io_iat_t type;

  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_IAT_TEMPERATURE;

  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;

  for(type = 0; type < ECU_CONFIG_IO_IAT_MAX; type++) {
    src = ctx->runtime.banked.raw.banks[bank].sensors_iat[type];
    if(src != NULL) {
      src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED];
      src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE];
      dest_ptr->value = src_read->value;
      dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
      if(dest_ptr->valid) {
        ctx->runtime.banked.source.banks[bank].data_iat.active_type = type;
      }
      return;
    }
  }

  memset(dest_ptr, 0, sizeof(*dest_ptr));
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_maf(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_MAF_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAF_MASSAIRFLOW;
  ecu_sensor_maf_t maf_current;
  uint32_t banks_per_maf = 0;

  maf_current = ctx->calibration->io.banked.global.common.sensor_maf[instance];
  if(maf_current < ECU_SENSOR_MAF_MAX) {
    banks_per_maf = banks_count;
  } else {
    maf_current = ctx->calibration->io.banked.banks[bank].common.sensor_maf[instance];
    if(maf_current < ECU_SENSOR_MAF_MAX) {
      for(ecu_bank_t b = 0; b < banks_count; b++) {
        if(ctx->calibration->io.banked.banks[b].common.sensor_maf[instance] == maf_current) {
          banks_per_maf++;
        }
      }
    }
  }

  if(banks_per_maf <= 0) {
    banks_per_maf = 1;
  }

  src = ctx->runtime.banked.raw.banks[bank].sensors_maf[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_MAF_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_MAF_READ_PARAM_MASSAIRFLOW];
    dest_ptr->value = src_read->value / banks_per_maf;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_map(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_MAP_MANIFOLD;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAP_PRESSURE;

  src = ctx->runtime.banked.raw.banks[bank].sensors_map[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_tps(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_banked_source_bank_input_ctx_t *dest_base;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_TPS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index;

  src = ctx->runtime.banked.raw.banks[bank].sensors_tps[instance];
  dest_base = ctx->runtime.banked.source.banks[bank].inputs;

  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_TPS_READ_PARAM_TRUSTED];

    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION];
    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_TPS_THROTTLE_POSITION;
    dest_ptr = &dest_base[dest_index].value;

    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);

    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TPS_READ_PARAM_THROTTLE_GEOMETRIC_AREA_ABS];
    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_TPS_GEOMETRIC_AREA;
    dest_ptr = &dest_base[dest_index].value;

    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_TPS_THROTTLE_POSITION;
    memset(&dest_base[dest_index].value, 0, sizeof(ecu_core_runtime_value_ctx_t));

    dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_TPS_GEOMETRIC_AREA;
    memset(&dest_base[dest_index].value, 0, sizeof(ecu_core_runtime_value_ctx_t));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_fps(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_FPS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_FPS_PRESSURE;

  src = ctx->runtime.banked.raw.banks[bank].sensors_fps[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}

STATIC_INLINE void core_calcdata_inputs_process_sensors_banked_fts(ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  const ecu_core_runtime_global_instance_parameters_ctx_t *src;
  const ecu_core_runtime_value_ctx_t *src_trusted;
  const ecu_core_runtime_value_ctx_t *src_read;
  ecu_core_runtime_value_ctx_t *dest_ptr;

  ecu_config_io_instance_t instance = ECU_CONFIG_IO_FTS_PRIMARY;
  ecu_config_calcdata_relation_input_source_index_t dest_index = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_FTS_TEMPERATURE;

  src = ctx->runtime.banked.raw.banks[bank].sensors_fts[instance];
  dest_ptr = &ctx->runtime.banked.source.banks[bank].inputs[dest_index].value;
  if(src != NULL) {
    src_trusted = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED];
    src_read = &src->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE];
    dest_ptr->value = src_read->value;
    dest_ptr->valid = core_calcdata_inputs_sensor_is_trusted(src_read, src_trusted);
  } else {
    memset(dest_ptr, 0, sizeof(*dest_ptr));
  }
}
