/*
 * calcdata_plan.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_CORE_INC_CALCDATA_PLAN_H_
#define CORE_CALCDATA_CORE_INC_CALCDATA_PLAN_H_

#include "calcdata_scheduler.h"

error_t calcdata_plan_configure(ecu_core_ctx_t *ctx);
void calcdata_plan_check_topology(ecu_core_ctx_t *ctx);
bool calcdata_plan_is_ready(void);
error_t calcdata_plan_get_diagnostic(const ecu_core_calcdata_diagnostic_t **diagnostic);
void calcdata_plan_process(ecu_core_ctx_t *ctx);
void calcdata_plan_commit(void);

#endif /* CORE_CALCDATA_CORE_INC_CALCDATA_PLAN_H_ */
