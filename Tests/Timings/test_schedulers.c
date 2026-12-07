#include "timings_fixture.h"
#include <assert.h>
#include <stdio.h>

static void test_injection_gate_drains_and_resumes(void)
{
  test_timings_setup(1u, true, false, false);
  const ecu_gpio_output_pin_t pin = test_injection.config.groups[0].cylinders[0].output_pin;
  test_timings_revolutions(1440.0f, false);
  assert(test_injection.pulse_request_counter[0][0] > 0u);
  for(unsigned i = 0; !test_pin_state(pin).active; i++) {
    assert(i < 130u);
    test_timings_step(6.0f, false);
  }
  const uint32_t requests = test_injection.pulse_request_counter[0][0];
  const uint32_t completed = test_pin_state(pin).pulses_completed;
  test_injection.inhibited[0][0] = true;
  assert(test_pin_state(pin).active);
  test_timings_revolutions(1440.0f, false);
  assert(test_injection.pulse_request_counter[0][0] == requests);
  assert(test_pin_state(pin).pulses_completed == completed + 1u);
  assert(!test_pin_state(pin).pending && !test_pin_state(pin).active);
  test_injection.inhibited[0][0] = false;
  test_timings_revolutions(1440.0f, false);
  assert(test_injection.pulse_request_counter[0][0] > requests);
  assert(test_pin_state(pin).pulses_completed > completed + 1u);
}

static void test_injection_empty_attempt_and_acceptance(void)
{
  test_timings_setup(1u, true, false, false);
  test_ignition.configured = false;
  const ecu_gpio_output_pin_t pin = test_injection.config.groups[0].cylinders[0].output_pin;
  test_injection.runtime.input_banked[0].injection_mass.value = 0.0f;
  test_timings_revolutions(1440.0f, false);
  const uint32_t requests = test_injection.pulse_request_counter[0][0];
  assert(requests > 0u && test_pin_state(pin).pulses_completed == 0u);
  assert(!test_pin_state(pin).pending);

  test_injection.inhibited[0][0] = true;
  test_ignition.runtime.cylinders[0].ignition_acceptance =
      (ecu_core_runtime_value_ctx_t) { 42.0f, true };
  test_timings_revolutions(1440.0f, false);
  assert(test_injection.pulse_request_counter[0][0] == requests);
  assert(test_ignition.runtime.cylinders[0].ignition_acceptance.value == 42.0f);
  assert(test_ignition.runtime.cylinders[0].ignition_acceptance.valid);

  test_injection.runtime.input_banked[0].allowed.valid = false;
  test_timings_step(6.0f, false);
  assert(!test_injection.runtime.groups[0].initialized);
  assert(test_injection.pulse_request_counter[0][0] == requests);
  assert(test_injection.inhibited[0][0]);
}

static void test_ignition_gate_preserves_active_dwell_and_other_group(void)
{
  test_timings_setup(1u, true, false, false);
  test_ignition.config.groups[1] = test_ignition.config.groups[0];
  test_ignition.config.groups[1].cylinders[0].output_pin = ECU_OUT_IGN2;
  const ecu_gpio_output_pin_t pin = test_ignition.config.groups[0].cylinders[0].output_pin;
  test_timings_revolutions(1440.0f, false);
  for(unsigned i = 0; !test_pin_state(pin).active; i++) {
    assert(i < 130u);
    test_timings_step(6.0f, false);
  }
  const uint32_t first = test_pin_state(pin).pulses_completed;
  const uint32_t second = test_pin_state(ECU_OUT_IGN2).pulses_completed;
  test_ignition.inhibited[0][0] = true;
  assert(test_pin_state(pin).active);
  test_timings_revolutions(1440.0f, false);
  assert(test_pin_state(pin).pulses_completed == first + 1u);
  assert(!test_pin_state(pin).pending);
  assert(test_pin_state(ECU_OUT_IGN2).pulses_completed > second + 1u);
  test_ignition.inhibited[0][0] = false;
  test_timings_revolutions(1440.0f, false);
  assert(test_pin_state(pin).pulses_completed > first + 1u);
}

static void test_paired_shared_output_ownership(void)
{
  test_timings_setup(4u, false, true, true);
  test_timings_revolutions(1440.0f, false);
  assert(test_injection.pulse_request_counter[0][0] > 0u);
  assert(test_injection.pulse_request_counter[0][1] > 0u);
  assert(test_injection.pulse_request_counter[0][2] == 0u);
  assert(test_injection.pulse_request_counter[0][3] == 0u);
  for(unsigned cy = 0; cy < 4u; cy++) {
    assert(test_pin_state(test_injection.config.groups[0].cylinders[cy].output_pin).pulses_completed > 0u);
    assert(test_pin_state(test_ignition.config.groups[0].cylinders[cy].output_pin).pulses_completed > 0u);
  }
}

int main(void)
{
  test_injection_gate_drains_and_resumes();
  test_injection_empty_attempt_and_acceptance();
  test_ignition_gate_preserves_active_dwell_and_other_group();
  test_paired_shared_output_ownership();
  puts("PASS: actual injection/ignition scheduler gates, drain, restart, zero fuel, acceptance, runtime clear, paired owner");
  return 0;
}
