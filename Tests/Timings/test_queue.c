#include "hardware.h"
#include <assert.h>
#include <stdio.h>

static queuedpulse_output_state_t state(output_id_t output)
{
  queuedpulse_output_state_t value;
  assert(queuedpulses_get_output_state(output, &value) == E_OK);
  assert(value.active == (test_outputs[output] != 0));
  assert(test_primask == 0u);
  return value;
}

static void test_natural_completion(void)
{
  test_hardware_reset(100u, 1u);
  assert(queuedpulses_schedule(0, 200, 300, 1, true) == E_OK);
  queuedpulse_output_state_t value = state(0);
  assert(value.pending && !value.active && value.pulses_completed == 0u);
  assert(!value.completion_valid);
  test_advance_to(200);
  value = state(0);
  assert(value.pending && value.active && value.pulses_completed == 0u);
  test_advance_to(299);
  assert(state(0).pulses_completed == 0u);
  test_advance_to(300);
  value = state(0);
  assert(!value.pending && !value.active && value.pulses_completed == 1u);
  assert(value.completion_valid);
  assert(value.pulse_completed_time == 300u);
  assert(test_event_count == 2u);
}

static void test_gap_and_shared_output(void)
{
  test_hardware_reset(100u, 1u);
  assert(queuedpulses_schedule(0, 200, 300, 1, true) == E_OK);
  assert(queuedpulses_schedule(0, 500, 600, 1, true) == E_OK);
  assert(queuedpulses_schedule(1, 250, 400, 1, false) == E_OK);
  test_advance_to(300);
  queuedpulse_output_state_t value = state(0);
  assert(value.pending && !value.active && value.pulses_completed == 1u);
  assert(value.pulse_completed_time == 300u);
  assert(state(1).active && state(1).pulses_completed == 0u);
  test_advance_to(400);
  assert(state(1).pulses_completed == 1u);
  assert(state(1).pulse_completed_time == 400u);
  test_advance_to(500);
  assert(state(0).active && state(0).pulses_completed == 1u);
  test_advance_to(600);
  value = state(0);
  assert(!value.pending && !value.active && value.pulses_completed == 2u);
  assert(value.pulse_completed_time == 600u);
}

static void test_reset_is_not_completion(void)
{
  test_hardware_reset(100u, 2u);
  assert(queuedpulses_schedule(0, 200, 300, 1, true) == E_OK);
  test_advance_to(300);
  assert(queuedpulses_schedule(0, 400, 600, 1, true) == E_OK);
  assert(queuedpulses_schedule(1, 500, 700, 1, false) == E_OK);
  test_advance_to(450);
  assert(queuedpulses_reset_output(0) == E_OK);
  queuedpulse_output_state_t value = state(0);
  assert(!value.pending && !value.active && value.pulses_completed == 1u);
  assert(value.completion_valid);
  assert(value.pulse_completed_time == 300u);
  assert(queuedpulses_reset_all() == E_OK);
  value = state(1);
  assert(!value.pending && !value.active && value.pulses_completed == 0u);
  assert(!value.completion_valid);
  test_advance_to(800);
  assert(state(0).pulses_completed == 1u && state(1).pulses_completed == 0u);
}

static void test_late_keep_width_and_contiguous_pulses(void)
{
  test_hardware_reset(250u, 1u);
  assert(queuedpulses_schedule(0, 200, 300, 1, true) == E_OK);
  assert(state(0).active);
  test_advance_to(300);
  assert(state(0).active && state(0).pulses_completed == 0u);
  test_advance_to(350);
  assert(!state(0).active && state(0).pulse_completed_time == 350u);

  assert(queuedpulses_schedule(0, 400, 600, 1, true) == E_OK);
  assert(queuedpulses_schedule(0, 450, 650, 1, true) == E_OK);
  test_advance_to(600);
  assert(state(0).active && state(0).pulses_completed == 1u);
  test_advance_to(800);
  assert(!state(0).pending && state(0).pulses_completed == 2u);
  assert(state(0).pulse_completed_time == 800u);
}

static void test_wrap_and_noop(void)
{
  time_us_t before_wrap = time_mask_us() - 99u;
  test_hardware_reset(before_wrap, 1u);
  assert(queuedpulses_schedule(0, time_add(before_wrap, 50u), 100u, 1, true) == E_OK);
  test_advance_to(0u);
  assert(state(0).active && state(0).pulses_completed == 0u);
  test_advance_to(100u);
  assert(!state(0).pending && state(0).pulses_completed == 1u);
  assert(state(0).pulse_completed_time == 100u);
  assert(queuedpulses_schedule(0, 200, 205, 1, true) == E_OK);
  assert(queuedpulses_schedule(0, 10, 20, 1, false) == E_OK);
  test_advance_to(300u);
  assert(!state(0).pending && state(0).pulses_completed == 1u);
}

static void test_status_validation(void)
{
  queuedpulse_output_state_t value;
  test_hardware_reset(100u, 1u);
  assert(queuedpulses_get_output_state(-1, &value) == E_PARAM);
  assert(queuedpulses_get_output_state(OUTPUTS_CHS_MAX, &value) == E_PARAM);
  assert(queuedpulses_get_output_state(0, NULL) == E_PARAM);
  assert(test_primask == 0u);
  test_primask = 1u;
  assert(queuedpulses_get_output_state(0, &value) == E_OK);
  assert(test_primask == 1u);
  test_primask = 0u;
}

int main(void)
{
  test_natural_completion();
  test_gap_and_shared_output();
  test_reset_is_not_completion();
  test_late_keep_width_and_contiguous_pulses();
  test_wrap_and_noop();
  test_status_validation();
  puts("PASS: actual queuedpulses.c completion, gaps, reset, late/overlap, shared timer, wrap, no-op, critical state");
  return 0;
}
