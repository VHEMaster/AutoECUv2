/*
 * calcdata_node.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_node.h"

static error_t calcdata_node_register(ecu_core_calcdata_registry_t *registry,
    const ecu_core_calcdata_node_t *node, ecu_bank_t banks)
{
  ecu_core_calcdata_instance_t *instance;
  error_t err;

  RETURN_IF(node == NULL || node->id >= CALCDATA_NODE_MAX, E_PARAM);
  registry->current.node = node->id;
  if(registry->depth >= CALCDATA_DEPTH_MAX) {
    registry->required = registry->depth + 1;
    registry->capacity = CALCDATA_DEPTH_MAX;
    return E_OVERFLOW;
  }
  RETURN_IF(node->steps_count && node->steps == NULL, E_PARAM);
  RETURN_IF(node->children_count && node->children == NULL, E_PARAM);
  for(uint32_t i = 0; i < registry->depth; i++) {
    RETURN_IF(registry->path[i] == node->id, E_INVALACT);
  }
  registry->path[registry->depth++] = node->id;
  RETURN_IF(registry->seen[node->id], E_EXISTS);
  registry->seen[node->id] = true;
  registry->parent[node->id] = registry->depth > 1 ? registry->path[registry->depth - 2] : CALCDATA_NODE_MAX;

  for(uint32_t i = 0; i < node->steps_count; i++) {
    const ecu_core_calcdata_step_t *step = &node->steps[i];
    uint32_t count = step->scope == CALCDATA_SCOPE_BANK ? banks : 1;

    registry->current.node = node->id;
    registry->current.step = step->id;
    RETURN_IF(step->scope == CALCDATA_SCOPE_CYLINDER, E_NOTSUPPORT);
    RETURN_IF(step->scope >= CALCDATA_SCOPE_MAX || step->process == NULL, E_PARAM);
    RETURN_IF(step->dependencies_count && step->dependencies == NULL, E_PARAM);
    RETURN_IF(step->outputs_count && step->outputs == NULL, E_PARAM);
    for(uint32_t j = 0; j < i; j++) {
      RETURN_IF(node->steps[j].id == step->id, E_EXISTS);
    }
    if(count > CALCDATA_STEPS_MAX - registry->count) {
      registry->required = registry->count + count;
      registry->capacity = CALCDATA_STEPS_MAX;
      return E_OVERFLOW;
    }
    for(uint32_t j = 0; j < count; j++) {
      registry->current.bank = step->scope == CALCDATA_SCOPE_BANK ? j : ECU_BANK_MAX;
      instance = &registry->instances[registry->count++];
      instance->location = registry->current;
      instance->step = step;
      instance->userdata = step->userdata;
    }
  }

  for(uint32_t i = 0; i < node->children_count; i++) {
    err = calcdata_node_register(registry, node->children[i], banks);
    RETURN_IF(err != E_OK, err);
  }
  registry->depth--;
  return E_OK;
}

error_t calcdata_nodes_register(ecu_core_calcdata_registry_t *registry,
    const ecu_core_calcdata_node_t * const *roots, uint32_t count, ecu_bank_t banks)
{
  error_t err;

  RETURN_IF(registry == NULL || roots == NULL || !banks || banks > ECU_BANK_MAX, E_PARAM);
  memset(registry, 0, sizeof(*registry));
  for(uint32_t i = 0; i < count; i++) {
    err = calcdata_node_register(registry, roots[i], banks);
    RETURN_IF(err != E_OK, err);
  }
  return E_OK;
}
