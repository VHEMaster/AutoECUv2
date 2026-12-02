/*
 * tps_private.h
 *
 *  Created on: 2 дек. 2026 г.
 *      Author: VHEMaster
 */

#ifndef SENSORS_TPS_INC_TPS_PRIVATE_H_
#define SENSORS_TPS_INC_TPS_PRIVATE_H_

#include "tps.h"

error_t tps_model_init(tps_ctx_t *ctx, const tps_config_effective_area_t *model_config);

#endif /* SENSORS_TPS_INC_TPS_PRIVATE_H_ */
