/*
 * calcdata_timings.h
 *
 *  Created on: Jun 1, 2025
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_INC_CORE_CALCDATA_TIMINGS_H_
#define CORE_CALCDATA_INC_CORE_CALCDATA_TIMINGS_H_

#include "calcdata.h"

void core_calcdata_timings_invalidate(ecu_core_ctx_t *ctx);
void core_calcdata_timings_read(ecu_core_ctx_t *ctx);
void core_calcdata_timings_write(ecu_core_ctx_t *ctx);

#endif /* CORE_CALCDATA_INC_CORE_CALCDATA_TIMINGS_H_ */
