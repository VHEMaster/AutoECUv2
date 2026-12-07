#include "hardware.h"
#include "queuedpulses_internal.h"
#include <assert.h>
#include <stdlib.h>

uint32_t test_primask;
DBGMCU_TypeDef test_debugmcu = { .CR = 1u };
static volatile time_us_t test_time;
static volatile time_tick_t test_tick;

static TIM_TypeDef test_timer_registers[QUEUEDPULSE_TIMERS];
static TIM_HandleTypeDef test_timers[QUEUEDPULSE_TIMERS];
static unsigned test_timer_count;
test_output_event_t test_events[4096];
unsigned test_event_count;
test_output_event_t test_completions[4096];
unsigned test_completion_count;
static uint32_t test_output_completions[OUTPUTS_CHS_MAX];
output_value_t test_outputs[OUTPUTS_CHS_MAX];

void test_breakpoint(void)
{
  abort();
}

HAL_StatusTypeDef HAL_TIM_RegisterCallback(TIM_HandleTypeDef *htim, int callback_id,
    pTIM_CallbackTypeDef callback)
{
  assert(callback_id == HAL_TIM_PERIOD_ELAPSED_CB_ID);
  htim->callback = callback;
  return HAL_OK;
}

void queuedpulses_internal_tim_enable(queuedpulse_timer_t *timer, uint32_t prd, uint32_t psc)
{
  assert(psc == 1u);
  timer->htim->deadline = time_add(time_now_us(), MAX(prd, 2u));
  timer->htim->enabled = 1;
}

void queuedpulses_internal_tim_disable(queuedpulse_timer_t *timer)
{
  timer->htim->enabled = 0;
}

error_t output_set_value(output_id_t output, output_value_t value)
{
  assert(output >= 0 && output < OUTPUTS_CHS_MAX);
  assert(test_event_count < ITEMSOF(test_events));
  test_events[test_event_count++] = (test_output_event_t) {
    .time = time_now_us(), .output = output, .value = value,
  };
  test_outputs[output] = value;
  return E_OK;
}

void test_set_time(time_us_t now)
{
  test_time = now & time_mask_us();
  test_tick = (now * 80u) & time_tick_mask();
}

void test_hardware_reset(time_us_t now, unsigned timers)
{
  assert(timers > 0 && timers <= QUEUEDPULSE_TIMERS);
  test_primask = 0;
  test_event_count = 0;
  test_completion_count = 0;
  memset(test_timers, 0, sizeof(test_timers));
  memset(test_timer_registers, 0, sizeof(test_timer_registers));
  memset(test_outputs, 0, sizeof(test_outputs));
  memset(test_output_completions, 0, sizeof(test_output_completions));
  time_init_timebase(&test_time);
  time_init_tickbase(&test_tick);
  test_set_time(now);
  assert(queuedpulses_init() == E_OK);
  test_timer_count = timers;
  for(unsigned i = 0; i < timers; i++) {
    test_timers[i].Instance = &test_timer_registers[i];
    assert(queuedpulses_timer_register(&test_timers[i], i + 1u) == E_OK);
  }
  for(output_id_t output = 0; output < OUTPUTS_CHS_MAX; output++) {
    assert(queuedpulses_output_configure(output, 1, 0) == E_OK);
  }
}

void test_advance_to(time_us_t target)
{
  unsigned iterations = 0;
  target &= time_mask_us();
  while(true) {
    TIM_HandleTypeDef *next = NULL;
    time_delta_us_t distance = time_diff(target, time_now_us());
    assert(distance <= (time_mask_us() >> 1u));
    for(unsigned i = 0; i < test_timer_count; i++) {
      TIM_HandleTypeDef *timer = &test_timers[i];
      if(timer->enabled) {
        time_delta_us_t candidate = time_diff(timer->deadline, time_now_us());
        if(candidate <= distance && (next == NULL || candidate < distance)) {
          next = timer;
          distance = candidate;
        }
      }
    }
    if(next == NULL) {
      break;
    }
    assert(test_primask == 0u);
    assert(++iterations < 4096u);
    test_set_time(next->deadline);
    next->callback(next);
    assert(test_primask == 0u);
    for(output_id_t output = 0; output < OUTPUTS_CHS_MAX; output++) {
      queuedpulse_output_state_t state;
      assert(queuedpulses_get_output_state(output, &state) == E_OK);
      while(test_output_completions[output] != state.pulses_completed) {
        assert(test_completion_count < ITEMSOF(test_completions));
        test_completions[test_completion_count++] = (test_output_event_t) {
          .time = state.pulse_completed_time, .output = output, .value = 0,
        };
        test_output_completions[output]++;
      }
    }
  }
  test_set_time(target);
}
