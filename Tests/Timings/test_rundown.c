#include "timings_fixture.h"
#include <assert.h>
#include <stdio.h>

static bool after_or_at(time_us_t time, time_us_t reference)
{
  return time_diff(time, reference) <= (time_mask_us() >> 1u);
}

static unsigned completed_after(ecu_gpio_output_pin_t pin, time_us_t reference, unsigned first_event)
{
  unsigned count = 0;
  for(unsigned event = first_event; event < test_completion_count; event++) {
    if(test_completions[event].output == pin &&
        after_or_at(test_completions[event].time, reference)) {
      count++;
    }
  }
  return count;
}

static void rundown_step(void)
{
  test_timings_step(6.0f, true);
  timing_base_loop_fast(&test_base);
}

static void finish_rundown(void)
{
  unsigned steps = 0;
  while(test_power_vote) {
    assert(++steps < 500u);
    rundown_step();
  }
  assert(!test_ignition_enable);
  for(unsigned cy = 0; cy < test_calibration.cylinders.cylinders_count; cy++) {
    assert(!test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pending);
    assert(!test_pin_state(test_ignition.config.groups[0].cylinders[cy].output_pin).pending);
  }
}

static void test_final_injection_and_ignition(unsigned cylinders, bool phased, bool shared,
    bool wrap, float initial_angle)
{
  test_timings_setup(cylinders, phased, shared, shared);
  if(wrap) {
    test_set_time(time_mask_us() - 150000u);
  }
  test_timings_revolutions(1440.0f + initial_angle, true);
  timing_base_loop_fast(&test_base);
  assert(test_ignition_enable);

  uint32_t injections_completed[ECU_CYLINDER_MAX];
  uint32_t requests_before[ECU_CYLINDER_MAX];
  unsigned outputs = shared ? cylinders / 2u : cylinders;
  for(unsigned cy = 0; cy < outputs; cy++) {
    injections_completed[cy] = test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pulses_completed;
    requests_before[cy] = test_injection.pulse_request_counter[0][cy];
  }
  unsigned first_event = test_completion_count;
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  assert(test_power_vote);
  finish_rundown();

  for(unsigned cy = 0; cy < outputs; cy++) {
    ecu_gpio_output_pin_t injection_pin = test_injection.config.groups[0].cylinders[cy].output_pin;
    ecu_gpio_output_pin_t ignition_pin = test_ignition.config.groups[0].cylinders[cy].output_pin;
    queuedpulse_output_state_t injection = test_pin_state(injection_pin);
    assert(injection.pulses_completed == injections_completed[cy] + 1u);
    assert(test_injection.pulse_request_counter[0][cy] - requests_before[cy] <= 1u);
    assert(completed_after(ignition_pin, injection.pulse_completed_time, first_event) == 1u);
    assert(after_or_at(test_power_reset_time, test_pin_state(ignition_pin).pulse_completed_time));
  }

  unsigned event_count = test_event_count;
  test_timings_revolutions(1440.0f, true);
  timing_base_loop_fast(&test_base);
  for(unsigned event = event_count; event < test_event_count; event++) {
    assert(test_events[event].value == 0);
  }
  assert(!test_power_vote);
}

static void test_cancel_and_restart(bool complete_first)
{
  test_timings_setup(4u, true, false, false);
  test_timings_revolutions(1440.0f, true);
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  if(complete_first) {
    finish_rundown();
  } else {
    for(unsigned i = 0; i < 10u; i++) {
      rundown_step();
    }
  }
  uint32_t requests[4];
  for(unsigned cy = 0; cy < 4u; cy++) {
    requests[cy] = test_injection.pulse_request_counter[0][cy];
  }
  test_power_mode = POWERMODING_MODE_IGNITION;
  timing_base_loop_fast(&test_base);
  test_timings_revolutions(1440.0f, true);
  timing_base_loop_fast(&test_base);
  assert(!test_power_vote && test_ignition_enable);
  for(unsigned cy = 0; cy < 4u; cy++) {
    assert(!test_injection.inhibited[0][cy]);
    assert(!test_ignition.inhibited[0][cy]);
    assert(test_injection.pulse_request_counter[0][cy] > requests[cy]);
  }
}

static void test_stop_without_more_ckp(void)
{
  test_timings_setup(1u, true, false, false);
  test_timings_revolutions(1440.0f, true);
  ecu_gpio_output_pin_t pin = test_injection.config.groups[0].cylinders[0].output_pin;
  for(unsigned i = 0; !test_pin_state(pin).active; i++) {
    assert(i < 130u);
    test_timings_step(6.0f, true);
  }
  uint32_t completed = test_pin_state(pin).pulses_completed;
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  test_base.data.crankshaft.mode = TIMING_CRANKSHAFT_MODE_IDLE;
  test_base.data.crankshaft.valid = false;
  test_base.data.crankshaft.sensor_data.validity = CKP_DATA_NONE;
  timing_base_signal_update_cb(&test_base, &test_base.data, &test_base.diag);
  for(unsigned i = 0; test_power_vote; i++) {
    assert(i < 100u);
    test_advance_to(time_add(time_now_us(), 600u));
    timing_base_loop_fast(&test_base);
  }
  assert(test_pin_state(pin).pulses_completed == completed + 1u);
  assert(!test_pin_state(pin).active && !test_pin_state(pin).pending);
  assert(!test_ignition_enable);
}

static void test_stopped_mode_blocks_and_reset_releases(void)
{
  test_timings_setup(4u, true, false, false);
  test_power_mode = POWERMODING_MODE_AWAKE;
  timing_base_loop_fast(&test_base);
  test_timings_revolutions(1440.0f, true);
  assert(!test_ignition_enable && !test_power_vote);
  for(unsigned cy = 0; cy < 4u; cy++) {
    assert(test_injection.pulse_request_counter[0][cy] == 0u);
    assert(test_pin_state(test_ignition.config.groups[0].cylinders[cy].output_pin).pulses_completed == 0u);
  }
  test_power_mode = POWERMODING_MODE_RUNNING;
  test_timings_revolutions(1440.0f, true);
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  assert(test_power_vote);
  assert(timing_base_reset(&test_base) == E_OK);
  assert(!test_power_vote && !test_ignition_enable);
}

static void test_zero_fuel_final_opportunities_finish(void)
{
  test_timings_setup(4u, true, false, false);
  test_injection.runtime.input_banked[0].injection_mass.value = 0.0f;
  test_timings_revolutions(1440.0f, true);
  uint32_t requests[4];
  for(unsigned cy = 0; cy < 4u; cy++) {
    requests[cy] = test_injection.pulse_request_counter[0][cy];
  }
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  finish_rundown();
  for(unsigned cy = 0; cy < 4u; cy++) {
    assert(test_injection.pulse_request_counter[0][cy] - requests[cy] <= 1u);
    assert(test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pulses_completed == 0u);
  }
}

static void wait_for_last_injection(void)
{
  unsigned steps = 0;
  while(!test_injection.inhibited[0][0] ||
      test_pin_state(test_injection.config.groups[0].cylinders[0].output_pin).pending) {
    assert(++steps < 150u);
    rundown_step();
  }
}

static void test_transient_ignition_input_does_not_consume_debt(void)
{
  test_timings_setup(1u, true, false, false);
  test_timings_revolutions(1440.0f, true);
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  wait_for_last_injection();
  assert(test_power_vote);
  test_ignition.runtime.input_banked[0].allowed.value = 0.0f;
  timing_base_loop_fast(&test_base);
  assert(test_power_vote);
  for(unsigned i = 0; i < 5u; i++) {
    rundown_step();
  }
  assert(test_power_vote);
  test_ignition.runtime.input_banked[0].allowed.value = 1.0f;
  finish_rundown();
  assert(after_or_at(test_pin_state(test_ignition.config.groups[0].cylinders[0].output_pin).pulse_completed_time,
      test_pin_state(test_injection.config.groups[0].cylinders[0].output_pin).pulse_completed_time));
}

static void test_multiple_ignition_groups_share_outputs(void)
{
  test_timings_setup(4u, true, false, false);
  for(unsigned gr = 1u; gr < IGNITION_CONFIG_GROUP_MAX; gr++) {
    test_ignition.config.groups[gr] = test_ignition.config.groups[0];
    test_ignition.config.groups[gr].mode = IGNITION_CONFIG_GROUP_MODE_SEMISEQUENTIAL_ONLY;
    for(unsigned cy = 0; cy < 4u; cy++) {
      test_ignition.config.groups[gr].cylinders[cy].output_pin =
          (ecu_gpio_output_pin_t)(ECU_OUT_IGN5 + 2u * (gr - 1u) + cy % 2u);
    }
  }
  test_timings_revolutions(1440.0f, true);
  uint32_t injections_completed[4];
  for(unsigned cy = 0; cy < 4u; cy++) {
    injections_completed[cy] = test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pulses_completed;
  }
  unsigned first_completion = test_completion_count;
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  for(unsigned i = 0; i < 5u; i++) {
    rundown_step();
  }
  test_power_mode = POWERMODING_MODE_IGN_INHIBITED;
  timing_base_loop_fast(&test_base);
  assert(test_power_vote);
  finish_rundown();
  for(unsigned cy = 0; cy < 4u; cy++) {
    queuedpulse_output_state_t injection = test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin);
    assert(injection.pulses_completed == injections_completed[cy] + 1u);
    for(unsigned gr = 0; gr < IGNITION_CONFIG_GROUP_MAX; gr++) {
      ecu_gpio_output_pin_t pin = test_ignition.config.groups[gr].cylinders[cy].output_pin;
      assert(completed_after(pin, injection.pulse_completed_time, first_completion) >= 1u);
      assert(!test_pin_state(pin).pending);
      assert(after_or_at(test_power_reset_time, test_pin_state(pin).pulse_completed_time));
    }
  }
}

static void test_disable_and_reconfigure_base(void)
{
  test_timings_setup(4u, true, false, false);
  test_timings_revolutions(1440.0f, true);
  test_power_mode = POWERMODING_MODE_IGN_RUNDOWN;
  timing_base_loop_fast(&test_base);
  assert(test_power_vote);
  timing_base_config_t config = test_base.config;
  config.enabled = false;
  assert(timing_base_configure(&test_base, &config) == E_OK);
  assert(!test_base.configured && !test_power_vote && !test_ignition_enable);
  uint32_t requests[4];
  for(unsigned cy = 0; cy < 4u; cy++) {
    requests[cy] = test_injection.pulse_request_counter[0][cy];
    assert(!test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pending);
    assert(!test_pin_state(test_ignition.config.groups[0].cylinders[cy].output_pin).pending);
    assert(test_injection.inhibited[0][cy] && test_ignition.inhibited[0][cy]);
  }
  unsigned events = test_event_count;
  test_timings_revolutions(1440.0f, true);
  timing_base_loop_fast(&test_base);
  assert(test_event_count == events);
  test_power_mode = POWERMODING_MODE_RUNNING;
  config.enabled = true;
  assert(timing_base_configure(&test_base, &config) == E_OK);
  test_timings_revolutions(1440.0f, true);
  assert(test_ignition_enable && !test_power_vote);
  for(unsigned cy = 0; cy < 4u; cy++) {
    assert(test_injection.pulse_request_counter[0][cy] > requests[cy]);
  }
  assert(timing_base_configure(&test_base, &test_base.config) == E_OK);
  assert(!test_ignition_enable && !test_power_vote);
  test_timings_step(6.0f, true);
  assert(test_ignition_enable);
}

int main(void)
{
  setbuf(stdout, NULL);
  test_final_injection_and_ignition(4u, true, false, false, 0.0f);
  test_final_injection_and_ignition(4u, true, false, false, 162.0f);
  puts("PASS: phased final injection/spark ordering at idle and active-pulse entry");
  test_final_injection_and_ignition(4u, false, true, false, 0.0f);
  test_final_injection_and_ignition(4u, false, false, false, 162.0f);
  puts("PASS: paired shared/distinct outputs stop after the next ignition end");
  test_final_injection_and_ignition(4u, true, false, true, 0.0f);
  puts("PASS: rundown crosses timebase wrap");
  test_cancel_and_restart(false);
  test_cancel_and_restart(true);
  puts("PASS: cancellation and restart after completion");
  test_stop_without_more_ckp();
  test_zero_fuel_final_opportunities_finish();
  puts("PASS: stopped engine and zero fuel release the request");
  test_transient_ignition_input_does_not_consume_debt();
  puts("PASS: transient ignition input does not consume remaining spark");
  test_multiple_ignition_groups_share_outputs();
  puts("PASS: multiple groups keep shared outputs until all associated cylinders finish, including INHIBITED transition");
  test_stopped_mode_blocks_and_reset_releases();
  test_disable_and_reconfigure_base();
  puts("PASS: actual base rundown final pulse/spark ordering, sequential/paired/shared, wrap, cancellation, restart, stopped engine, reset");
  return 0;
}
