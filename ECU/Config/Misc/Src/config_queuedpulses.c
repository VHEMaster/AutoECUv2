/*
 * config_queuedpulses.c
 *
 *  Created on: Apr 5, 2024
 *      Author: VHEMaster
 */

#include "config_queuedpulses.h"
#include "config_extern.h"
#include "compiler.h"

static TIM_HandleTypeDef * const ecu_config_queuedpulses_timers[ECU_QUEUEDPULSES_TIMERS_MAX] = {
    &htim13,
    &htim14,
    &htim16,
    &htim17,
};

error_t ecu_config_queuedpulses_init(void)
{
  error_t err = E_OK;

  do {
    err = queuedpulses_init();
    BREAK_IF(err != E_OK);

    for(int i = 0; i < ITEMSOF(ecu_config_queuedpulses_timers); i++) {
      err = queuedpulses_timer_register(ecu_config_queuedpulses_timers[i]);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
