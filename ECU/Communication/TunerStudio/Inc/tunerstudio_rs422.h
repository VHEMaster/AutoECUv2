/*
 * tunerstudio_rs422.h
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_RS422_H_
#define COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_RS422_H_

#include "tunerstudio_types.h"

bool tunerstudio_rs422_select(tunerstudio_ctx_t *ctx);
void tunerstudio_rs422_loop(tunerstudio_ctx_t *ctx);

#endif /* COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_RS422_H_ */
