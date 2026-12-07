/*
 * queuedpulses.h
 *
 *  Created on: Mar 25, 2024
 *      Author: VHEMaster
 */

#ifndef DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_H_
#define DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_H_

#include "common.h"
#include "time.h"
#include "gpio.h"
#include "outputs.h"

#define QUEUEDPULSE_TIMERS              4u
#define QUEUEDPULSE_QUEUE_ENTRIES       32u
#define QUEUEDPULSE_MAX_EVENTS_PER_IRQ  8u
#define QUEUEDPULSE_MINIMUM_PULSE_US    10u

typedef struct {
    bool pending;
    bool active;
    bool completion_valid;
    uint32_t pulses_completed;
    time_us_t pulse_completed_time;
}queuedpulse_output_state_t;

error_t queuedpulses_init(void);
void queuedpulses_loop_main(void);
void queuedpulses_loop_slow(void);
void queuedpulses_loop_fast(void);

error_t queuedpulses_timer_register(TIM_HandleTypeDef *htim, IRQn_Type irq);
error_t queuedpulses_output_configure(output_id_t output, output_value_t value_on, output_value_t value_off);
error_t queuedpulses_get_output_state(output_id_t output, queuedpulse_output_state_t *state);
error_t queuedpulses_enqueue(output_id_t output, time_us_t deadline);
error_t queuedpulses_enqueue_ex(output_id_t output, time_us_t deadline, output_value_t value_on);
error_t queuedpulses_reset_output(output_id_t output);
error_t queuedpulses_reset_all(void);

error_t queuedpulses_schedule(output_id_t output, time_us_t start, time_us_t end,
    output_value_t value_on, bool keep_width);


#endif /* DRIVERS_QUEUEDPULSES_INC_QUEUEDPULSES_H_ */
