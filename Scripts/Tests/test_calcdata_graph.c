/*
 * test_calcdata_graph.c
 *
 *  Created on: Dec 19, 2026
 *      Author: VHEMaster
 */

#include "calcdata_graph.h"
#include "config_calcdata.h"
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
    for(uint32_t j = 0; j < plan.count; j++) {
      assert(position(plan.nodes[j]) == j);
    }
  }

  puts("CalcData graph tests passed");
  return 0;
}
