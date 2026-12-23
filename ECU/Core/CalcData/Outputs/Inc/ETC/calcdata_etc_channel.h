/*
 * calcdata_etc_channel.h
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#ifndef CORE_CALCDATA_ETC_INC_CALCDATA_ETC_CHANNEL_H_
#define CORE_CALCDATA_ETC_INC_CALCDATA_ETC_CHANNEL_H_

#include "config_global.h"

STATIC_INLINE uint32_t etc_channel(const ecu_core_ctx_t *ctx, ecu_bank_t bank)
{
  uint32_t channel = ctx->calibration->io.banked.global.common.module_etc[ECU_CONFIG_IO_ETC_PRIMARY];

  if(channel >= ECU_MODULE_ETC_MAX) {
    channel = ctx->calibration->io.banked.banks[bank].common.module_etc[ECU_CONFIG_IO_ETC_PRIMARY];
  }
  return channel;
}

#endif /* CORE_CALCDATA_ETC_INC_CALCDATA_ETC_CHANNEL_H_ */
