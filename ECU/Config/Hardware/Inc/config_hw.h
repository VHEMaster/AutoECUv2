/*
 * config.h
 *
 *  Created on: Apr 3, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_INC_CONFIG_H_
#define CONFIG_INC_CONFIG_H_

#include "common.h"
#include "time.h"

#ifdef CORE_CM7
#include "config_gpio.h"
#endif /* CORE_CM7 */

void ecu_config_ll_init(void);
void ecu_config_init_swi(void);
void ecu_config_init_counter(void);
void ecu_config_start_counter(void);
void ecu_config_start_periodic_timers(void (*func_tim_slow_irq_cb)(void), void (*func_tim_comm_irq_cb)(void), pTIM_CallbackTypeDef func_tim_fast_irq_cb);

void ecu_config_set_ignition_enabled(bool enabled);
void ecu_config_iwgd_refresh(void);

void ecu_config_sleep_enter(time_delta_us_t poll_period);
void ecu_config_sleep_exit(void);
void ecu_config_sleep_wait(void);
bool ecu_config_sleep_poll(void);
void ecu_config_sleep_notify(void);

#endif /* CONFIG_INC_CONFIG_H_ */
