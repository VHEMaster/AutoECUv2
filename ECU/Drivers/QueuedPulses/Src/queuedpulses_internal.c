/*
 * queuedpulses_internal.c
 *
 *  Created on: Mar 26, 2024
 *      Author: VHEMaster
 */

#include "queuedpulses_internal.h"

ITCM_FUNC void queuedpulses_internal_tim_enable_scaled(queuedpulse_timer_t *timer, uint32_t period)
{
  TIM_TypeDef *tim = timer->instance;
  uint32_t prescaler = (uint32_t)timer->prescaler_default + 1u;

  while(period > QUEUEDPULSE_TIMER_PERIOD && prescaler <= QUEUEDPULSE_TIMER_PERIOD / 2u) {
    period >>= 1u;
    prescaler <<= 1u;
  }

  // A distant deadline can take two or more hardware intervals.
  period = MIN(period, QUEUEDPULSE_TIMER_PERIOD);
  timer->prescaler_scaled = prescaler - 1u != timer->prescaler_default;
  tim->PSC = prescaler - 1u;
  tim->EGR = TIM_EGR_UG;
  tim->CNT = QUEUEDPULSE_TIMER_PERIOD - MAX(period, 2u);
  tim->CR1 = QUEUEDPULSE_TIMER_CR1 | TIM_CR1_CEN;
}

ITCM_FUNC void queuedpulses_internal_tim_disable(queuedpulse_timer_t *timer)
{
  TIM_TypeDef *tim = timer->instance;
  tim->CR1 = QUEUEDPULSE_TIMER_CR1;
  // Reset the prescaler phase for a subsequent start. URS suppresses UIF on UG.
  tim->EGR = TIM_EGR_UG;
  tim->SR = (uint32_t)~TIM_SR_UIF;
}
