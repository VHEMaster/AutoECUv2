/*
 * calcdata_stepper_channel.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_CHANNEL_H_
#define CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_CHANNEL_H_

#include "config_global.h"

STATIC_INLINE uint32_t stepper_channel(const ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  uint32_t channel = ctx->calibration->io.banked.global.common.device_stepper[ECU_CONFIG_IO_STEPPER_IDLEVALVE];

  if(channel >= ECU_DEVICE_STEPPER_MAX) {
    channel = ctx->calibration->io.banked.banks[bank].common.device_stepper[ECU_CONFIG_IO_STEPPER_IDLEVALVE];
  }
  return channel;
}

#endif /* CORE_CALCDATA_STEPPER_INC_CALCDATA_STEPPER_CHANNEL_H_ */
