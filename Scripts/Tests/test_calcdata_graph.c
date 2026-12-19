/*
 * test_calcdata_graph.c
 *
 *  Created on: Dec 19, 2026
 *      Author: VHEMaster
 */

#include "calcdata_graph.h"
#include "config_calcdata.h"
#include "calcdata_proc.h"
#include <assert.h>
#include <stdio.h>

static ecu_config_calcdata_t config;
static ecu_core_calcdata_plan_t plan;

static uint32_t position(uint32_t node)
{
  for(uint32_t i = 0; i < plan.count; i++) {
    if(plan.nodes[i] == node) {
      return i;
    }
  }

  return CALCDATA_NODE_MAX;
}

static void test_history(void)
{
  static ecu_core_ctx_t ctx;
  static ecu_core_calcdata_execution_ctx_t execution;
  static ecu_config_engine_calibration_t calibration;
  static ecu_core_runtime_value_ctx_t values[ECU_BANK_MAX][ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX + 1][ECU_CALCDATA_BANK_READ_PARAM_MAX];
  const ecu_config_calcdata_output_data_index_t output = CALCDATA_OUTPUT_IAT_ALPHA_BLENDING;
  const ecu_config_calcdata_relation_input_source_index_t source = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_CKP_RPM;
  ecu_config_calcdata_output_data_item_t *variants = calibration.calcdata.output_data.items[output].variants;
  ecu_core_runtime_global_ctx_t *global = &ctx.runtime.global;
  ecu_core_runtime_value_ctx_t *result;
  ecu_core_runtime_value_ctx_t sample = { .valid = true };

  ctx.calibration = &calibration;
  ctx.calcdata = &execution;
  global->banks_count = ECU_BANK_MAX;
  assert(ecu_calibration_calcdata_get_default_config(0, &calibration.calcdata) == E_OK);
  variants[1].data_1d.source_x.source = source;
  variants[0] = variants[1];
  variants[1].data_1d.source_x.time = CALCDATA_DEPENDENCY_CURRENT;
  for(uint32_t i = 0; i < 16; i++) {
    calibration.tables.tables_1d_16[1].table[i] = i;
    calibration.tables.tables_1d_16[12].table[i] = i * 2;
  }

  assert(core_calcdata_plan_configure(&ctx) == E_OK);
  assert(execution.plan.history_count == 1);
  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    global->parameters.calcdata[ECU_CALCDATA_TYPE_BANK][b].params[ECU_COMMON_READ] = values[b][ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX];
    for(uint32_t i = 0; i < ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_MAX; i++) {
      global->parameters_virtual[i].calcdata[ECU_CALCDATA_TYPE_BANK][b].params[ECU_COMMON_READ] = values[b][i];
    }
    sample.value = 2 + b;
    assert(core_calcdata_proc_set_input(&ctx, b, source, &sample) == E_OK);
  }

  assert(core_calcdata_proc_calc_output(&ctx, output, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL) == E_OK);
  assert(!ctx.runtime.banked.source.banks[0].outputs[output].variants[0].valid);
  core_calcdata_history_commit(&ctx);
  sample.value = 9;
  assert(core_calcdata_proc_set_input(&ctx, ECU_BANK_MAX, source, &sample) == E_OK);
  assert(core_calcdata_proc_calc_output(&ctx, output, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL) == E_OK);
  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    result = ctx.runtime.banked.source.banks[b].outputs[output].variants;
    assert(result[0].valid && result[0].value == (2 + b) * 2);
    assert(result[1].valid && result[1].value == 18);
  }

  assert(core_calcdata_proc_set_input(&ctx, ECU_BANK_MAX, source, NULL) == E_OK);
  core_calcdata_history_commit(&ctx);
  assert(!execution.previous[0][source].valid);
  assert(core_calcdata_plan_configure(&ctx) == E_OK);
  assert(!execution.previous[1][source].valid);
}

int main(void)
{
  ecu_config_calcdata_output_data_varianted_item_t *outputs = config.output_data.items;
  ecu_config_calcdata_relation_input_select_t *axis;
  ecu_config_calcdata_processing_flags_t *flags = &config.processing_flags;

  assert(ecu_calibration_calcdata_get_default_config(0, &config) == E_OK);
  assert(core_calcdata_graph_build(&config, &plan) == E_OK);
  assert(plan.history_count == 2);
  assert(position(CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD) <
      position(CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE)));
  assert(position(CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE)) <
      position(CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE));
  assert(position(CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE) <
      position(CALCDATA_RELATION_INPUT_SOURCE_CALC_MASS_AIR_FLOW));
  assert(position(CALCDATA_RELATION_INPUT_SOURCE_CALC_IDLE_TARGET_RPM_DEVIATION) <
      position(CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_P)));
  assert(position(CALCDATA_NODE_ETC) < position(CALCDATA_NODE_IGNITION));

  axis = &outputs[CALCDATA_OUTPUT_IAT_ALPHA_BLENDING].variants[0].data_2d.source_y;
  axis->time = CALCDATA_DEPENDENCY_CURRENT;
  assert(core_calcdata_graph_build(&config, &plan) == E_INVALACT);
  assert(plan.count == 0 && plan.cycle_length == 4);
  flags->disable_air = true;
  assert(core_calcdata_graph_build(&config, &plan) == E_OK);
  assert(plan.history_count == 0);
  assert(position(CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE) < plan.count);
  flags->disable_air = false;
  axis->source = CALCDATA_RELATION_INPUT_SOURCE_MAX;
  assert(core_calcdata_graph_build(&config, &plan) == E_PARAM);
  assert(plan.failed_node == CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_ALPHA_BLENDING));
  axis->source = CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAP_PRESSURE;
  assert(core_calcdata_graph_build(&config, &plan) == E_OK);
  assert(plan.history_count == 1);

  assert(ecu_calibration_calcdata_get_default_config(0, &config) == E_OK);
  axis = &outputs[CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY].variants[1].data_2d.source_y;
  axis->source = CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE;
  assert(core_calcdata_graph_build(&config, &plan) == E_INVALACT);
  assert(plan.cycle_length == 2);
  axis->time = CALCDATA_DEPENDENCY_PREVIOUS;
  assert(core_calcdata_graph_build(&config, &plan) == E_OK);
  assert(plan.history_count == 2);
  axis->variant = CALCDATA_RELATION_INPUT_VARIANTED_ITEM_MAX;
  assert(core_calcdata_graph_build(&config, &plan) == E_PARAM);

  assert(ecu_calibration_calcdata_get_default_config(0, &config) == E_OK);
  config.setup.idle.regulator_mode = CALCDATA_IDLE_REGULATOR_STEPPER;
  config.setup.idle.use_reg_pid_rpm = true;
  assert(core_calcdata_graph_build(&config, &plan) == E_OK);
  assert(position(CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_P)) < position(CALCDATA_NODE_STEPPER));
  assert(position(CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_P)) == CALCDATA_NODE_MAX);

  assert(ecu_calibration_calcdata_get_default_config(0, &config) == E_OK);
  for(uint32_t i = 0; i < 512; i++) {
    flags->disable_air = (i & 1u) != 0;
    flags->disable_idle = (i & 2u) != 0;
    flags->disable_ignition = (i & 4u) != 0;
    flags->disable_injection = (i & 8u) != 0;
    flags->disable_etc = (i & 16u) != 0;
    flags->disable_stepper = (i & 32u) != 0;
    flags->disable_knockwindow = (i & 64u) != 0;
    flags->disable_startup = (i & 128u) != 0;
    flags->disable_engine = (i & 256u) != 0;
    assert(core_calcdata_graph_build(&config, &plan) == E_OK);
    assert((plan.count == 0) == flags->disable_engine);
    assert((position(CALCDATA_NODE_INJECTION) < plan.count) == (!flags->disable_engine && !flags->disable_injection));
    assert((position(CALCDATA_NODE_IGNITION) < plan.count) == (!flags->disable_engine && !flags->disable_ignition));
    assert((position(CALCDATA_NODE_ETC) < plan.count) == (!flags->disable_engine && !flags->disable_etc));
    assert((position(CALCDATA_NODE_STEPPER) < plan.count) == (!flags->disable_engine && !flags->disable_stepper));
    assert((position(CALCDATA_NODE_TPS) < plan.count) == (!flags->disable_engine && !flags->disable_idle));
    assert((position(CALCDATA_NODE_KNOCKWINDOW) < plan.count) == (!flags->disable_engine && !flags->disable_knockwindow));
    for(uint32_t j = 0; j < plan.count; j++) {
      assert(position(plan.nodes[j]) == j);
    }
  }

  test_history();
  puts("CalcData graph tests passed");
  return 0;
}
