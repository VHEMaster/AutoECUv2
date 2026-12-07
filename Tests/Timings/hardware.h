#ifndef TEST_HARDWARE_H_
#define TEST_HARDWARE_H_

#include "queuedpulses.h"

typedef struct {
  time_us_t time;
  output_id_t output;
  output_value_t value;
} test_output_event_t;

extern test_output_event_t test_events[4096];
extern unsigned test_event_count;
extern test_output_event_t test_completions[4096];
extern unsigned test_completion_count;
extern output_value_t test_outputs[OUTPUTS_CHS_MAX];

void test_hardware_reset(time_us_t now, unsigned timers);
void test_advance_to(time_us_t target);
void test_set_time(time_us_t now);

#endif
