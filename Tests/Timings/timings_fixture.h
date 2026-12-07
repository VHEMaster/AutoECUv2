#ifndef TEST_TIMINGS_FIXTURE_H_
#define TEST_TIMINGS_FIXTURE_H_

#include "hardware.h"
#include "config_global.h"
#include "timing_common.h"

extern timing_base_ctx_t test_base;
extern ignition_ctx_t test_ignition;
extern injection_ctx_t test_injection;
extern ecu_config_engine_calibration_t test_calibration;
extern ecu_powermoding_mode_t test_power_mode;
extern bool test_power_vote;
extern bool test_ignition_enable;
extern unsigned test_power_requests;
extern unsigned test_power_resets;
extern time_us_t test_power_reset_time;

void test_timings_setup(unsigned cylinders, bool phased, bool shared_injection, bool shared_ignition);
void test_timings_position(float position);
void test_timings_step(float degrees, bool call_base);
void test_timings_revolutions(float degrees, bool call_base);
queuedpulse_output_state_t test_pin_state(ecu_gpio_output_pin_t pin);

#endif
