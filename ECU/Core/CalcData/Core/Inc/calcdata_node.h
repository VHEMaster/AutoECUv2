/*
 * calcdata_node.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_NODE_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_NODE_H_

#include "calcdata_resolver.h"

#define CALCDATA_DEPTH_MAX 8
#define CALCDATA_NODES_MAX 32
#define CALCDATA_STEPS_MAX 256

typedef enum {
  CALCDATA_NODE_SENSORS = 0,
  CALCDATA_NODE_TABLES,
  CALCDATA_NODE_AIR,
  CALCDATA_NODE_ENGINE_STATE,
  CALCDATA_NODE_ETC,
  CALCDATA_NODE_STEPPER,
  CALCDATA_NODE_TPS,
  CALCDATA_NODE_IGNITION,
  CALCDATA_NODE_KNOCK_WINDOW,
  CALCDATA_NODE_INJECTION,
  CALCDATA_NODE_MAX
}ecu_core_calcdata_node_id_t;

typedef uint16_t ecu_core_calcdata_step_id_t;

typedef struct ecu_core_calcdata_builder_tag ecu_core_calcdata_builder_t;

typedef enum {
  CALCDATA_SCOPE_GLOBAL = 0,
  CALCDATA_SCOPE_BANK,
  CALCDATA_SCOPE_CYLINDER,
  CALCDATA_SCOPE_MAX
}ecu_core_calcdata_scope_t;

typedef void (*ecu_core_calcdata_step_process_func_t)(
    ecu_core_ctx_t *ctx, const void *userdata);

typedef error_t (*ecu_core_calcdata_step_configure_func_t)(
    const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);

typedef struct {
    ecu_core_calcdata_step_id_t id;
    ecu_core_calcdata_scope_t scope;

    ecu_core_calcdata_step_process_func_t process;
    ecu_core_calcdata_step_configure_func_t configure;
    const void *userdata;

    const ecu_core_calcdata_dependency_t *dependencies;
    uint32_t dependencies_count;

    const ecu_core_calcdata_parameter_ref_t *outputs;
    uint32_t outputs_count;
}ecu_core_calcdata_step_t;

typedef struct ecu_core_calcdata_node_tag {
    uint16_t id;

    const ecu_core_calcdata_step_t *steps;
    uint32_t steps_count;

    const struct ecu_core_calcdata_node_tag * const *children;
    uint32_t children_count;
}ecu_core_calcdata_node_t;

typedef struct {
    ecu_core_calcdata_step_process_func_t process;
    const void *userdata;
}ecu_core_calcdata_execution_item_t;

typedef struct {
    const ecu_core_calcdata_execution_item_t *items;
    uint32_t count;
}ecu_core_calcdata_execution_plan_t;

typedef struct {
    ecu_core_calcdata_node_id_t node;
    uint16_t group;
    ecu_core_calcdata_step_id_t step;
    ecu_bank_t bank;
}ecu_core_calcdata_location_t;

typedef struct {
    ecu_core_calcdata_location_t location;
    const ecu_core_calcdata_step_t *step;
    const ecu_core_calcdata_binding_t *inputs;
    const ecu_core_calcdata_binding_t *outputs;
    uint16_t inputs_count;
    uint16_t outputs_count;
    const void *userdata;
}ecu_core_calcdata_instance_t;

typedef struct {
    ecu_core_calcdata_instance_t instances[CALCDATA_STEPS_MAX];
    uint32_t count;
    const ecu_core_calcdata_node_t *nodes[CALCDATA_NODES_MAX];
    uint16_t parent[CALCDATA_NODES_MAX];
    uint16_t nodes_count;
    uint32_t required;
    uint32_t capacity;
    ecu_core_calcdata_location_t current;
}ecu_core_calcdata_registry_t;

error_t calcdata_sensors_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_air_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_engine_state_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_etc_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_stepper_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_tps_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_ignition_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_knock_window_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_injection_get_node(const ecu_core_calcdata_node_t **node);
error_t calcdata_tables_get_node(const ecu_core_calcdata_node_t **node);

error_t calcdata_nodes_register(ecu_core_calcdata_registry_t *registry,
    const ecu_core_calcdata_node_t * const *roots, uint32_t count, ecu_bank_t banks);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_NODE_H_ */
