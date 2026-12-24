/*
 * calcdata_resolver.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_RESOLVER_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_RESOLVER_H_

#include "calcdata.h"
#include "versioned_calcdata_ref.h"

typedef struct {
    ecu_config_parameter_id_t id;
    const ecu_core_runtime_value_ctx_t *value;
}ecu_core_calcdata_binding_t;

error_t calcdata_resolve(const ecu_core_ctx_t *ctx, ecu_bank_t bank, ecu_cylinder_t cylinder,
    const ecu_core_calcdata_parameter_ref_t *ref, ecu_core_calcdata_binding_t *binding);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_RESOLVER_H_ */
