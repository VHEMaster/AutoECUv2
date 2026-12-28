/*
 * config_common.h
 *
 *  Created on: Nov 9, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_COMMON_INC_CONFIG_COMMON_H_
#define CONFIG_COMMON_INC_CONFIG_COMMON_H_

#include "common.h"

#ifdef CORE_CM7
#include "core.h"
#endif /* CORE_CM7 */

#include "config_common_types.h"

#ifdef CORE_CM7
error_t ecu_config_common_init(ecu_core_ctx_t *ctx);
void ecu_config_common_invalidate(void);
void ecu_config_common_io_apply(const ecu_core_ctx_t *ctx);
#endif /* CORE_CM7 */
void ecu_config_common_ipc_init(void);
void ecu_config_common_ipc_loop(void);

/* Slot names are defined in versioned_io.h. Resolve again after applying calibration. */
const ecu_config_common_io_role_t *ecu_config_common_get_io_role(ecu_core_calcdata_io_role_t role);
error_t ecu_config_common_resolve_io(ecu_core_calcdata_io_role_t role, ecu_config_common_io_scope_t scope,
    uint32_t slot, ecu_config_common_read_write_t read_write, uint32_t parameter, ecu_config_parameter_id_t *id);

error_t ecu_config_common_get_entity_max(ecu_config_common_entity_t *entity_max);
error_t ecu_config_common_get_entity_type_max(ecu_config_common_entity_t entity, ecu_config_common_entity_type_t *type_max);
error_t ecu_config_common_get_entity_type_instance_max(ecu_config_common_entity_t entity, ecu_config_common_entity_type_t type, ecu_config_common_entity_instance_t *instance_max);
error_t ecu_config_common_get_entity_type_params_count(ecu_config_common_entity_t entity, ecu_config_common_entity_type_t type, ecu_config_common_read_write_t read_write, ecu_runtime_param_index_t *params_max);
error_t ecu_config_common_get_entity_type_instance_params(ecu_config_common_entity_t entity, ecu_config_common_entity_type_t type, ecu_config_common_entity_instance_t instance, ecu_config_common_read_write_t read_write, ecu_core_runtime_value_ctx_t **params, ecu_runtime_param_index_t *params_max);

#ifdef CORE_CM7
void ecu_config_common_external_read(void);
#endif /* CORE_CM7 */
error_t ecu_config_common_set_external_parameter(ecu_config_parameter_id_t id, const ecu_core_runtime_value_ctx_t *value);

error_t ecu_config_common_get_source_parameter_ptr_by_id(ecu_config_parameter_id_t id,
    ecu_config_common_overall_source_t source, ecu_core_runtime_value_ctx_t **parameter);
error_t ecu_config_common_get_parameter_index_by_id(ecu_config_parameter_id_t id, uint32_t *index);
error_t ecu_config_common_get_parameter_ptr_by_id(ecu_config_parameter_id_t id, ecu_core_runtime_value_ctx_t **parameter);
error_t ecu_config_common_get_parameter_value_by_id(ecu_config_parameter_id_t id, ecu_core_runtime_value_ctx_t *parameter);

#endif /* CONFIG_COMMON_INC_CONFIG_COMMON_H_ */
