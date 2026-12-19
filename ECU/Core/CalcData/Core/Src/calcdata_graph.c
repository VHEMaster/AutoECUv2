/*
 * calcdata_graph.c
 *
 *  Created on: Dec 19, 2026
 *      Author: VHEMaster
 */

#include "calcdata_graph.h"
#include "calcdata_dependencies.h"
#include <string.h>

typedef struct {
    bool active[CALCDATA_NODE_MAX];
    uint32_t dependencies[CALCDATA_NODE_MAX][(CALCDATA_NODE_MAX + 31u) / 32u];
}ecu_core_calcdata_graph_t;

static void calcdata_graph_select(const ecu_config_calcdata_t *config, ecu_core_calcdata_graph_t *graph)
{
  const ecu_config_calcdata_processing_flags_t *processing = &config->processing_flags;
  const ecu_config_calcdata_setup_idle_t *idle = &config->setup.idle;

  // Disabled calculated inputs still publish their virtual source.
  for(uint32_t i = CALCDATA_RELATION_INPUT_SOURCE_CALC_FIRST; i < CALCDATA_RELATION_INPUT_SOURCE_MAX; i++) {
    graph->active[i] = true;
  }

  graph->active[CALCDATA_NODE_RUNUP] = true;
  graph->active[CALCDATA_NODE_STEPPER] = !processing->disable_stepper;
  graph->active[CALCDATA_NODE_ETC] = !processing->disable_etc;
  graph->active[CALCDATA_NODE_TPS] = !processing->disable_idle;
  graph->active[CALCDATA_NODE_IGNITION] = !processing->disable_ignition;
  graph->active[CALCDATA_NODE_INJECTION] = !processing->disable_injection;
  graph->active[CALCDATA_NODE_KNOCKWINDOW] = !processing->disable_knockwindow;


  if(!processing->disable_air) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_ALPHA_BLENDING)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE)] = true;
  }

  if(!processing->disable_ignition) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_IGNITION_ADVANCE)] = true;
  }
  if(!processing->disable_injection) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_INJECTION_PHASE)] = true;
  }

  if(!processing->disable_startup) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_POS_INJ_INFLUENCE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_LARGE_INJ_CHARGE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_SMALL_INJ_CHARGE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_RUNUP_INJ_DURATION)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_RUNUP_IGN_DURATION)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_RUNUP_IGN_ADVANCE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_COLD_INJ_CORR)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_COLD_INJ_TIME)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STARTUP_ECON_BYPASS_TIME)] = true;
  }

  if(!processing->disable_injection) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_WARMUP_IDLE_INJ_CORR)] = true;
  }

  if(!processing->disable_idle) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_L)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_H)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_TARGET_RPM)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_TARGET_IGNITION_ADVANCE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_TARGET_MASS_AIR_FLOW)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_INITIAL_IGNITION_ADVANCE)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_TPS_IGNITION_CTRL)] = true;

    if(idle->use_reg_pid_rpm) {
      switch(idle->regulator_mode) {
        case CALCDATA_IDLE_REGULATOR_STEPPER:
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_P)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_I)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_D)] = true;
          break;
        case CALCDATA_IDLE_REGULATOR_ETC:
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_P)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_I)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_D)] = true;
          break;
        default:
          break;
      }
    }
    if(idle->use_reg_pid_maf) {
      switch(idle->regulator_mode) {
        case CALCDATA_IDLE_REGULATOR_STEPPER:
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_P)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_I)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_D)] = true;
          break;
        case CALCDATA_IDLE_REGULATOR_ETC:
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_P)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_I)] = true;
          graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_D)] = true;
          break;
        default:
          break;
      }
    }

    if(idle->use_ign_pid_rpm) {
      graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_P)] = true;
      graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_I)] = true;
      graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_D)] = true;
    }
  }

  if(!processing->disable_stepper) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STEPPER_IDLEVALVE_RUNDOWN_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STEPPER_IDLEVALVE_STARTUP_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STEPPER_IDLEVALVE_IDLE_TARGET_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME)] = true;
  }
  if(!processing->disable_etc) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_STOPPED_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_RUNDOWN_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_STARTUP_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_IDLE_TARGET_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_RUNNING_POS)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_RUNUP_MOVE_TIME)] = true;
  }
  graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_ETC_APS_IGNITION_CTRL)] = true;

  if(!processing->disable_air) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY)] = true;
  }
  if(!processing->disable_ignition) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IGNITION_ADVANCE)] = true;
  }
  if(!processing->disable_injection) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_AIR_TO_FUEL_RATIO)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_INJECTION_PHASE)] = true;
  }

  if(!processing->disable_knockwindow) {
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_KNOCK_WINDOW_START)] = true;
    graph->active[CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_KNOCK_WINDOW_END)] = true;
  }
}

static void calcdata_graph_link(ecu_core_calcdata_graph_t *graph, uint32_t node, uint32_t source)
{
  // Sensors and disabled table overrides are available before execution.
  if(graph->active[source]) {
    graph->dependencies[node][source / 32u] |= 1u << (source % 32u);
  }
}

static error_t calcdata_graph_axis(const ecu_config_calcdata_t *config, ecu_core_calcdata_graph_t *graph,
    ecu_core_calcdata_plan_t *plan, const ecu_config_calcdata_relation_input_select_t *axis)
{
  const ecu_config_calcdata_relation_input_varianted_item_t *input;
  ecu_config_tables_table_index_t table;

  RETURN_IF(axis->source >= CALCDATA_RELATION_INPUT_SOURCE_MAX, E_PARAM);
  RETURN_IF(axis->time >= CALCDATA_DEPENDENCY_MAX, E_PARAM);
  input = &config->relation_sources.items[axis->source];
  RETURN_IF(input->variations > CALCDATA_RELATION_INPUT_VARIANTED_ITEM_MAX, E_PARAM);
  RETURN_IF(axis->variant >= input->variations, E_PARAM);
  table = input->variants[axis->variant].table_index;
  RETURN_IF(table < ECU_CONFIG_TABLE_1D_32_START || table >= ECU_CONFIG_TABLE_MAX, E_PARAM);

  if(axis->time == CALCDATA_DEPENDENCY_CURRENT) {
    calcdata_graph_link(graph, plan->failed_node, axis->source);
  } else {
    for(uint32_t i = 0; i < plan->history_count; i++) {
      RETURN_IF(plan->history_sources[i] == axis->source, E_OK);
    }
    plan->history_sources[plan->history_count++] = axis->source;
  }

  return E_OK;
}

static error_t calcdata_graph_table(const ecu_config_calcdata_t *config, ecu_core_calcdata_graph_t *graph,
    ecu_core_calcdata_plan_t *plan, ecu_config_calcdata_output_data_index_t output)
{
  error_t err = E_OK;
  const ecu_config_calcdata_output_data_varianted_item_t *data = &config->output_data.items[output];
  const ecu_config_calcdata_output_data_item_t *item;

  RETURN_IF(data->variations > CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, E_PARAM);
  for(uint32_t v = 0; v < data->variations; v++) {
    item = &data->variants[v];
    switch(item->type) {
      case CALCDATA_OUTPUT_TYPE_FAILSAFE:
      case CALCDATA_OUTPUT_TYPE_NONE:
        break;
      case CALCDATA_OUTPUT_TYPE_1D:
        BREAK_IF_ACTION(item->data_1d.table_index < ECU_CONFIG_TABLE_1D_32_START ||
            item->data_1d.table_index >= ECU_CONFIG_TABLE_MAX, err = E_PARAM);
        err = calcdata_graph_axis(config, graph, plan, &item->data_1d.source_x);
        break;
      case CALCDATA_OUTPUT_TYPE_2D:
        BREAK_IF_ACTION(item->data_2d.table_index < ECU_CONFIG_TABLE_2D_32X32_START ||
            item->data_2d.table_index >= ECU_CONFIG_TABLE_1D_32_START, err = E_PARAM);
        err = calcdata_graph_axis(config, graph, plan, &item->data_2d.source_x);
        BREAK_IF(err != E_OK);
        err = calcdata_graph_axis(config, graph, plan, &item->data_2d.source_y);
        break;
      default:
        err = E_PARAM;
        break;
    }
    BREAK_IF(err != E_OK);
  }

  return err;
}

static error_t calcdata_graph_air(const ecu_config_calcdata_t *config, ecu_core_calcdata_graph_t *graph)
{
  const ecu_config_calcdata_setup_air_calc_model_source_t *source;
  const ecu_config_calcdata_output_data_varianted_item_t *outputs = config->output_data.items;
  const uint32_t node = CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE;

  for(uint32_t i = 0; i < ECU_CONFIG_IO_IAT_MAX; i++) {
    RETURN_IF(config->setup.iat_model.sensors[i].alpha_blending.calc_variant >=
        outputs[CALCDATA_OUTPUT_IAT_ALPHA_BLENDING].variations, E_PARAM);
  }

  // Include every fallback model reachable during a sensor failure.
  for(uint32_t i = 0; i < CALCDATA_AIR_CALC_MODEL_INDEX_MAX; i++) {
    source = &config->setup.air_calc_model.sources[i];
    BREAK_IF(source->model == CALCDATA_AIR_CALC_MODEL_SOURCE_NONE);
    RETURN_IF(source->model >= CALCDATA_AIR_CALC_MODEL_SOURCE_MAX, E_PARAM);
    RETURN_IF(source->ve_out_variant >= outputs[CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY].variations, E_PARAM);
    calcdata_graph_link(graph, node, CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY));

    RETURN_IF(source->iat_influence.direct_type >= CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_MAX, E_PARAM);
    if(source->iat_influence.direct_type == CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_TABLE) {
      RETURN_IF(source->iat_influence.direct_table_variant >= outputs[CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE].variations, E_PARAM);
      calcdata_graph_link(graph, node, CALCDATA_NODE_TABLE(CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE));
    } else if(source->iat_influence.direct_type == CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_RECALC) {
      calcdata_graph_link(graph, node, CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD);
    }
  }

  return E_OK;
}

static uint32_t calcdata_graph_pending(const ecu_core_calcdata_graph_t *graph, uint32_t node)
{
  uint32_t mask;

  for(uint32_t i = 0; i < ITEMSOF(graph->dependencies[node]); i++) {
    mask = graph->dependencies[node][i];
    if(mask != 0) {
      return i * 32u + __builtin_ctz(mask);
    }
  }

  return CALCDATA_NODE_MAX;
}

static error_t calcdata_graph_sort(ecu_core_calcdata_graph_t *graph, ecu_core_calcdata_plan_t *plan)
{
  uint32_t node;
  uint32_t pending;
  uint32_t start;

  while(true) {
    pending = CALCDATA_NODE_MAX;
    for(node = 0; node < CALCDATA_NODE_MAX; node++) {
      CONTINUE_IF(!graph->active[node]);
      pending = node;
      BREAK_IF(calcdata_graph_pending(graph, node) == CALCDATA_NODE_MAX);
    }
    BREAK_IF(pending == CALCDATA_NODE_MAX);

    if(node == CALCDATA_NODE_MAX) {
      // Follow unresolved predecessors and discard the tail leading into the cycle.
      plan->count = 0;
      node = pending;
      while(graph->active[node]) {
        graph->active[node] = false;
        plan->nodes[plan->cycle_length++] = node;
        node = calcdata_graph_pending(graph, node);
      }
      for(start = 0; start < plan->cycle_length; start++) {
        BREAK_IF(plan->nodes[start] == node);
      }
      plan->failed_node = node;
      plan->cycle_length -= start;
      memmove(plan->nodes, &plan->nodes[start], plan->cycle_length);
      return E_INVALACT;
    }

    plan->nodes[plan->count++] = node;
    graph->active[node] = false;
    for(uint32_t i = 0; i < CALCDATA_NODE_MAX; i++) {
      graph->dependencies[i][node / 32u] &= ~(1u << (node % 32u));
    }
  }

  return E_OK;
}

error_t core_calcdata_graph_build(const ecu_config_calcdata_t *config, ecu_core_calcdata_plan_t *plan)
{
  error_t err = E_OK;
  ecu_core_calcdata_graph_t graph = {0};
  const ecu_core_calcdata_dependency_t *dependency;

  do {
    BREAK_IF_ACTION(plan == NULL, err = E_PARAM);
    memset(plan, 0, sizeof(*plan));
    plan->failed_node = CALCDATA_NODE_MAX;
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);
    BREAK_IF(config->processing_flags.disable_engine);

    calcdata_graph_select(config, &graph);
    for(uint32_t i = 0; i < ITEMSOF(calcdata_dependencies); i++) {
      dependency = &calcdata_dependencies[i];
      CONTINUE_IF(config->processing_flags.disable_air &&
          (dependency->node == CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD ||
          dependency->node == CALCDATA_RELATION_INPUT_SOURCE_CALC_MASS_AIR_FLOW));
      CONTINUE_IF(config->processing_flags.disable_idle &&
          dependency->node == CALCDATA_RELATION_INPUT_SOURCE_CALC_IDLE_TARGET_RPM_DEVIATION);
      calcdata_graph_link(&graph, dependency->node, dependency->source);
    }

    for(ecu_config_calcdata_output_data_index_t i = 0; i < CALCDATA_OUTPUT_MAX; i++) {
      CONTINUE_IF(!graph.active[CALCDATA_NODE_TABLE(i)]);
      plan->failed_node = CALCDATA_NODE_TABLE(i);
      err = calcdata_graph_table(config, &graph, plan, i);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    if(!config->processing_flags.disable_air) {
      plan->failed_node = CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE;
      err = calcdata_graph_air(config, &graph);
      BREAK_IF(err != E_OK);
    }

    plan->failed_node = CALCDATA_NODE_MAX;
    err = calcdata_graph_sort(&graph, plan);

  } while(0);

  return err;
}

error_t core_calcdata_plan_configure(ecu_core_ctx_t *ctx)
{
  RETURN_IF(ctx == NULL || ctx->calcdata == NULL || ctx->calibration == NULL, E_PARAM);

  memset(ctx->calcdata->previous, 0, sizeof(ctx->calcdata->previous));
  return core_calcdata_graph_build(&ctx->calibration->calcdata, &ctx->calcdata->plan);
}

void core_calcdata_history_commit(ecu_core_ctx_t *ctx)
{
  const ecu_core_calcdata_plan_t *plan = &ctx->calcdata->plan;
  ecu_config_calcdata_relation_input_source_index_t source;

  for(uint32_t i = 0; i < plan->history_count; i++) {
    source = plan->history_sources[i];
    for(ecu_bank_t b = 0; b < ctx->runtime.global.banks_count; b++) {
      ctx->calcdata->previous[b][source] = ctx->runtime.banked.source.banks[b].inputs[source].value;
    }
  }
}
