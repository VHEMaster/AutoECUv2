/*
 * queuedpulses_internal.h
 *
 *  Created on: Mar 26, 2024
 *      Author: VHEMaster
 */

#ifndef DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_INTERNAL_H_
#define DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_INTERNAL_H_

#include "queuedpulses.h"
#include "config_hw.h"
#include "compiler.h"

#define QUEUEDPULSE_ENTRIES_BITMAP_MAX UINT_MAX

typedef struct queuedpulse_entry_tag queuedpulse_entry_t;
typedef struct queuedpulse_timer_tag queuedpulse_timer_t;
typedef struct queuedpulse_output_tag queuedpulse_output_t;

typedef struct queuedpulse_entry_tag {
    queuedpulse_output_t *output_assigned;
    time_us_t pulse_deadline;
    queuedpulse_entry_t *next;
    queuedpulse_entry_t *out_seq_next;
    uint32_t mask;
    output_value_t value_on;
}queuedpulse_entry_t;

typedef struct queuedpulse_timer_tag {
    TIM_TypeDef *instance;
    queuedpulse_entry_t *entry_assigned;
    queuedpulse_entry_t *entry_tail;
    uint16_t prescaler_default;
    uint8_t mask;
    bool prescaler_scaled;
}queuedpulse_timer_t;

typedef struct queuedpulse_output_tag {
    queuedpulse_entry_t *queue_entry;
    queuedpulse_entry_t *queue_tail;
    queuedpulse_timer_t *timer;
    output_value_t value_on;
    output_value_t value_off;
    output_value_t value_cur;
    output_id_t id;
}queuedpulse_output_t;

typedef struct {
    queuedpulse_entry_t entries[QUEUEDPULSE_QUEUE_ENTRIES];
    uint32_t entries_bitmap;
}queuedpulse_queue_t;

typedef struct {
    queuedpulse_queue_t queue;
    queuedpulse_output_t outputs[OUTPUTS_CHS_MAX];
    queuedpulse_timer_t timers[QUEUEDPULSE_TIMERS];
    uint32_t timers_free;
    uint32_t timers_count;
    uint32_t timer_index_next;

}queuedpulse_ctx_t;

#define QUEUEDPULSE_TIMER_PERIOD   0x10000u
#define QUEUEDPULSE_TIMER_CR1      (TIM_CR1_OPM | TIM_CR1_URS)

void queuedpulses_internal_tim_enable_scaled(queuedpulse_timer_t *timer, uint32_t period);
void queuedpulses_internal_tim_disable(queuedpulse_timer_t *timer);

STATIC_INLINE void queuedpulses_internal_tim_enable(queuedpulse_timer_t *timer, uint32_t period)
{
  if(period <= QUEUEDPULSE_TIMER_PERIOD && !timer->prescaler_scaled) {
    TIM_TypeDef *tim = timer->instance;
    tim->CNT = QUEUEDPULSE_TIMER_PERIOD - MAX(period, 2u);
    tim->CR1 = QUEUEDPULSE_TIMER_CR1 | TIM_CR1_CEN;
  } else {
    queuedpulses_internal_tim_enable_scaled(timer, period);
  }
}

#endif /* DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_INTERNAL_H_ */
