/*
 * calcdata_node.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_node.h"

static error_t calcdata_steps_register(ecu_core_calcdata_registry_t *registry,
    const ecu_core_calcdata_node_t *node, ecu_bank_t banks)
{
  error_t err = E_OK;
  ecu_core_calcdata_instance_t *instance;
  const ecu_core_calcdata_step_t *step;
  uint32_t count;

  do {
    for(uint32_t i = 0; i < node->steps_count; i++) {
      step = &node->steps[i];
      count = step->scope == CALCDATA_SCOPE_BANK ? banks : 1;
      registry->current.step = step->id;

      BREAK_IF_ACTION(step->scope == CALCDATA_SCOPE_CYLINDER, err = E_NOTSUPPORT);
      BREAK_IF_ACTION(step->scope >= CALCDATA_SCOPE_MAX || step->process == NULL, err = E_PARAM);
      BREAK_IF_ACTION(step->dependencies_count && step->dependencies == NULL, err = E_PARAM);
      BREAK_IF_ACTION(step->outputs_count && step->outputs == NULL, err = E_PARAM);

      for(uint32_t j = 0; j < i; j++) {
        BREAK_IF_ACTION(node->steps[j].id == step->id, err = E_EXISTS);
      }
      BREAK_IF(err != E_OK);

      if(count > CALCDATA_STEPS_MAX - registry->count) {
        registry->required = registry->count + count;
        registry->capacity = CALCDATA_STEPS_MAX;
        err = E_OVERFLOW;
        break;
      }

      for(uint32_t j = 0; j < count; j++) {
        registry->current.bank = step->scope == CALCDATA_SCOPE_BANK ? j : ECU_BANK_MAX;
        instance = &registry->instances[registry->count++];
        instance->location = registry->current;
        instance->step = step;
        instance->userdata = step->userdata;
      }

    }

  } while(0);

  return err;
}

static error_t calcdata_node_register(ecu_core_calcdata_registry_t *registry,
    ecu_core_calcdata_node_get_func_t get_node, ecu_bank_t banks, uint16_t parent, uint32_t depth)
{
  error_t err = E_OK;
  uint16_t group = registry->nodes_count;
  const ecu_core_calcdata_node_t *node = NULL;

  do {
    BREAK_IF_ACTION(get_node == NULL, err = E_PARAM);
    err = get_node(&node);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    BREAK_IF_ACTION(node->steps_count && node->steps == NULL, err = E_PARAM);
    BREAK_IF_ACTION(node->children_count && node->children == NULL, err = E_PARAM);
    if(!depth) {
      BREAK_IF_ACTION(node->id >= CALCDATA_NODE_MAX, err = E_PARAM);
      registry->current.node = node->id;
    }
    if(depth >= CALCDATA_DEPTH_MAX || group >= CALCDATA_NODES_MAX) {
      registry->capacity = depth >= CALCDATA_DEPTH_MAX ? CALCDATA_DEPTH_MAX : CALCDATA_NODES_MAX;
      registry->required = registry->capacity + 1;
      err = E_OVERFLOW;
      break;
    }

    for(uint16_t i = parent; i != CALCDATA_NODES_MAX; i = registry->parent[i]) {
      BREAK_IF_ACTION(registry->nodes[i] == node, err = E_INVALACT);
    }
    BREAK_IF(err != E_OK);

    for(uint16_t i = 0; i < group; i++) {
      BREAK_IF_ACTION(registry->nodes[i] == node, err = E_EXISTS);
      BREAK_IF_ACTION(registry->parent[i] == parent && registry->nodes[i]->id == node->id, err = E_EXISTS);
    }
    BREAK_IF(err != E_OK);

    registry->nodes[group] = node;
    registry->parent[group] = parent;
    registry->nodes_count++;
    registry->current.group = group;

    err = calcdata_steps_register(registry, node, banks);
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < node->children_count; i++) {
      err = calcdata_node_register(registry, node->children[i], banks, group, depth + 1);
      BREAK_IF(err != E_OK);
    }

  } while(0);

  return err;
}

error_t calcdata_nodes_register(ecu_core_calcdata_registry_t *registry,
    const ecu_core_calcdata_node_get_func_t *roots, uint32_t count, ecu_bank_t banks)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(registry == NULL || roots == NULL, err = E_PARAM);
    BREAK_IF_ACTION(!banks || banks > ECU_BANK_MAX, err = E_PARAM);

    for(uint32_t i = 0; i < count; i++) {
      err = calcdata_node_register(registry, roots[i], banks, CALCDATA_NODES_MAX, 0);
      BREAK_IF(err != E_OK);
    }

  } while(0);

  return err;
}
