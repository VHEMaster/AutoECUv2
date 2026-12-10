/*
 * tps_private.h
 *
 *  Created on: 2 дек. 2026 г.
 *      Author: VHEMaster
 */

#ifndef SENSORS_TPS_INC_TPS_PRIVATE_H_
#define SENSORS_TPS_INC_TPS_PRIVATE_H_

#include "tps.h"

error_t tps_area_init(tps_ctx_t *ctx, const tps_config_geometric_area_t *config, tps_config_geometric_area_type_t type);

error_t tps_area_calculate(tps_ctx_t *ctx, float position, float *p_area_rel, float *p_area_abs);
error_t tps_position_from_area(tps_ctx_t *ctx, float geometric_area, float *p_position);

#endif /* SENSORS_TPS_INC_TPS_PRIVATE_H_ */
