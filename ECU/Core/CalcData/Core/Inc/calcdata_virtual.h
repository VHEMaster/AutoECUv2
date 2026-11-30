/*
 * calcdata_virtual.h
 *
 *  Created on: Nov 3, 2025
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_VIRTUAL_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_VIRTUAL_H_

#include "calcdata.h"

bool calcdata_virtual_is_overridden(const ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param);

const ecu_core_runtime_value_ctx_t *calcdata_virtual_publish(ecu_core_ctx_t *ctx,
    ecu_calcdata_type_t type, uint32_t instance, ecu_runtime_param_index_t param,
    const ecu_core_runtime_value_ctx_t *value);

void calcdata_virtual_read(ecu_core_ctx_t *ctx);
void calcdata_virtual_read_calcdata(ecu_core_ctx_t *ctx, bool banks_only);
void calcdata_virtual_prepare_write(ecu_core_ctx_t *ctx);
void calcdata_virtual_write(ecu_core_ctx_t *ctx);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_VIRTUAL_H_ */
