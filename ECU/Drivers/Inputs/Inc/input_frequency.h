#ifndef DRIVERS_INPUTS_INC_INPUT_FREQUENCY_H_
#define DRIVERS_INPUTS_INC_INPUT_FREQUENCY_H_

#include "common.h"
#include "config_gpio.h"
#include "time.h"

#define INPUT_FREQUENCY_TIMEOUT_US (100 * TIME_US_IN_MS)

typedef struct {
    time_us_t time;
    float frequency;
    bool captured;
}input_frequency_edge_t;

typedef struct {
    input_frequency_edge_t edges[2];
    uint8_t index;
    ATOMIC_LOCK_TYPE process;
}input_frequency_t;

STATIC_INLINE void input_frequency_capture(input_frequency_t *ctx, ecu_gpio_input_level_t level)
{
  time_us_t now;
  uint8_t index;
  input_frequency_edge_t *edge;
  time_delta_us_t delta;

  if(!ATOMIC_TRY_LOCK(ctx->process)) {
    return;
  }

  now = time_now_us();
  index = level <= ECU_IN_LEVEL_HIGH ? level : ctx->index;
  edge = &ctx->edges[index];
  delta = time_diff(now, edge->time);

  if(!edge->captured || delta >= INPUT_FREQUENCY_TIMEOUT_US) {
    edge->frequency = 0.0f;
  } else if(delta > 0) {
    edge->frequency = (float)TIME_US_IN_S / (float)delta;
  }
  edge->time = now;
  edge->captured = true;
  ctx->index ^= 1u;
  ATOMIC_RELEASE(ctx->process);
}

STATIC_INLINE bool input_frequency_read(input_frequency_t *ctx, float *value)
{
  time_us_t now;
  input_frequency_edge_t *edge;
  float sum = 0.0f;
  uint8_t count = 0;

  if(!ATOMIC_TRY_LOCK(ctx->process)) {
    *value = 0.0f;
    return false;
  }

  now = time_now_us();
  for(uint8_t i = 0; i < ITEMSOF(ctx->edges); i++) {
    edge = &ctx->edges[i];
    if(edge->captured && time_diff(now, edge->time) >= INPUT_FREQUENCY_TIMEOUT_US) {
      // Forget the previous edge before the microsecond counter wraps.
      *edge = (input_frequency_edge_t){0};
    }
    if(edge->frequency > 0.0f) {
      sum += edge->frequency;
      count++;
    }
  }
  ATOMIC_RELEASE(ctx->process);

  *value = count > 0 ? sum / count : 0.0f;
  return count != 0;
}

#endif /* DRIVERS_INPUTS_INC_INPUT_FREQUENCY_H_ */
