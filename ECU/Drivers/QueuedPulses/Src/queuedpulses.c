/*
 * queuedpulses.c
 *
 *  Created on: Mar 25, 2024
 *      Author: VHEMaster
 */

#include <string.h>
#include "queuedpulses.h"
#include "queuedpulses_internal.h"
#include "compiler.h"

static queuedpulse_ctx_t queuedpulse_ctx;

error_t queuedpulses_init(void)
{
  error_t err = E_OK;

  memset(&queuedpulse_ctx, 0u, sizeof(queuedpulse_ctx));

  for(int i = 0; i < QUEUEDPULSE_QUEUE_ENTRIES; i++) {
    queuedpulse_ctx.queue.entries[i].mask = 1u << i;
  }

  for(int i = 0; i < OUTPUTS_CHS_MAX; i++) {
    queuedpulse_ctx.outputs[i].id = i;
  }

  for(int i = 0; i < QUEUEDPULSE_TIMERS; i++) {
    queuedpulse_ctx.timers[i].mask = 1u << i;
  }

  return err;
}

error_t queuedpulses_timer_register(TIM_HandleTypeDef *htim)
{
  queuedpulse_timer_t *timer;
  TIM_TypeDef *tim;

  RETURN_IF(htim == NULL || htim->Instance == NULL, E_PARAM);
  RETURN_IF(queuedpulse_ctx.timers_count >= QUEUEDPULSE_TIMERS, E_OVERFLOW);

  timer = &queuedpulse_ctx.timers[queuedpulse_ctx.timers_count];
  tim = htim->Instance;
  timer->instance = tim;
  timer->prescaler_default = tim->PSC;

  // The driver owns this timer. Keep ARR and UIE fixed for one-shot updates.
  tim->CR1 = QUEUEDPULSE_TIMER_CR1;
  tim->ARR = QUEUEDPULSE_TIMER_PERIOD - 1u;
  tim->EGR = TIM_EGR_UG;
  tim->SR = (uint32_t)~TIM_SR_UIF;
  tim->DIER = TIM_DIER_UIE;
  htim->usrdata[0] = timer;

  queuedpulse_ctx.timers_free |= timer->mask;
  queuedpulse_ctx.timers_count++;

  return E_OK;
}

error_t queuedpulses_output_configure(output_id_t output, output_value_t value_on, output_value_t value_off)
{
  error_t err = E_OK;
  queuedpulse_output_t *out;

  do {
    if(output < 0 || output >= OUTPUTS_CHS_MAX) {
      err = E_PARAM;
      break;
    }
    out = &queuedpulse_ctx.outputs[output];
    out->value_on = value_on;
    out->value_off = value_off;

  } while(0);

  return err;
}

OPTIMIZE_FAST
STATIC_INLINE time_delta_us_t queuedpulses_remaining(time_us_t deadline, time_us_t now)
{
  time_delta_us_t delta = time_diff(deadline, now);
  return delta <= (time_mask_us() >> 1u) ? delta : 0u;
}

OPTIMIZE_FAST
ITCM_FUNC static void queuedpulses_tim_handler(queuedpulse_timer_t *timer)
{
  queuedpulse_entry_t *entry = timer->entry_assigned;
  queuedpulse_entry_t *next, *out_next;
  queuedpulse_output_t *out;
  time_delta_us_t remaining = queuedpulses_remaining(entry->pulse_deadline, time_now_us());
  output_value_t value;

  for(uint32_t i = 0u; i < QUEUEDPULSE_MAX_EVENTS_PER_IRQ; i++) {
    if(remaining != 0u) {
      queuedpulses_internal_tim_enable(timer, remaining);
      return;
    }

    out = entry->output_assigned;
    out_next = entry->out_seq_next;
    value = out_next != NULL ? out_next->value_on : out->value_off;
    if(out->value_cur != value) {
      (void)output_set_value(out->id, value);
      out->value_cur = value;
    }

    out->queue_entry = out_next;
    if(out_next == NULL) {
      out->queue_tail = NULL;
      out->timer = NULL;
    }

    next = entry->next;
    // Released entries are fully initialized on the next allocation.
    queuedpulse_ctx.queue.entries_bitmap &= ~entry->mask;
    timer->entry_assigned = next;
    if(next == NULL) {
      timer->entry_tail = NULL;
      queuedpulse_ctx.timers_free |= timer->mask;
      return;
    }
    entry = next;
    remaining = queuedpulses_remaining(entry->pulse_deadline, time_now_us());
  }

  queuedpulses_internal_tim_enable(timer, remaining);
}

OPTIMIZE_FAST
ITCM_FUNC void queuedpulses_tim_irq_handler(TIM_HandleTypeDef *htim)
{
  queuedpulse_timer_t *timer = htim->usrdata[0];
  uint32_t prim = EnterCritical();

  if(timer != NULL && (timer->instance->SR & TIM_SR_UIF) != 0u) {
    timer->instance->SR = (uint32_t)~TIM_SR_UIF;
    if(timer->entry_assigned != NULL) {
      queuedpulses_tim_handler(timer);
    }
  }

  ExitCritical(prim);
}

OPTIMIZE_FAST
ITCM_FUNC error_t queuedpulses_enqueue(output_id_t output, time_us_t deadline)
{
  error_t err = E_OK;
  queuedpulse_output_t *out = NULL;
  do {
    BREAK_IF_ACTION(output < 0 || output >= OUTPUTS_CHS_MAX, err = E_PARAM);

    out = &queuedpulse_ctx.outputs[output];

    err = queuedpulses_enqueue_ex(output, deadline, out->value_on);

  } while(0);

  return err;
}

OPTIMIZE_SIZE
ITCM_FUNC __attribute__((noinline)) static void queuedpulses_insert_pulse(queuedpulse_timer_t *timer,
    queuedpulse_entry_t *tail, queuedpulse_entry_t *first, queuedpulse_entry_t *last, time_us_t now)
{
  queuedpulse_entry_t **link;
  time_delta_us_t delta = queuedpulses_remaining(first->pulse_deadline, now);

  if(timer->entry_tail == NULL || queuedpulses_remaining(timer->entry_tail->pulse_deadline, now) <= delta) {
    first->next = first != last ? last : NULL;
    last->next = NULL;
    if(timer->entry_tail != NULL) {
      timer->entry_tail->next = first;
    } else {
      timer->entry_assigned = first;
    }
    timer->entry_tail = last;
    return;
  }

  link = tail != NULL ? &tail->next : &timer->entry_assigned;

  while(*link != NULL && queuedpulses_remaining((*link)->pulse_deadline, now) <= delta) {
    link = &(*link)->next;
  }

  first->next = *link;
  *link = first;

  if(first != last) {
    delta = queuedpulses_remaining(last->pulse_deadline, now);
    link = &first->next;

    while(*link != NULL && queuedpulses_remaining((*link)->pulse_deadline, now) <= delta) {
      link = &(*link)->next;
    }

    last->next = *link;
    *link = last;
  }

  if(last->next == NULL) {
    timer->entry_tail = last;
  }
}

OPTIMIZE_SIZE
__attribute__((noinline)) static error_t queuedpulses_schedule_gap_locked(queuedpulse_output_t *out,
    time_delta_us_t lead, time_delta_us_t end_delta, output_value_t value_on,
    bool keep_width, time_us_t now, time_delta_us_t width)
{
  queuedpulse_timer_t *timer = out->timer;
  queuedpulse_entry_t *previous = NULL;
  queuedpulse_entry_t *gap = out->queue_entry;
  queuedpulse_entry_t *first = NULL, *last = NULL;
  queuedpulse_entry_t *old_head = timer->entry_assigned;
  time_delta_us_t begin = 0u, finish, start_delta, limit;
  const time_delta_us_t max_delay = time_mask_us() >> 1u;
  uint32_t free, used = 0u, index;
  bool waiting, reuse_end;
  error_t err = E_OK;

  do {
    while(true) {
      finish = gap != NULL ? queuedpulses_remaining(gap->pulse_deadline, now) : max_delay;
      if(gap == NULL || gap->value_on == out->value_off) {
        start_delta = begin;
        if(!keep_width && previous != NULL && previous->value_on != out->value_off) {
          start_delta += QUEUEDPULSE_MINIMUM_PULSE_US;
        }
        if(start_delta < lead) {
          start_delta = lead;
        }
        limit = finish;
        if(!keep_width && gap != NULL && gap->out_seq_next != NULL &&
            gap->out_seq_next->value_on != out->value_off) {
          limit = finish >= QUEUEDPULSE_MINIMUM_PULSE_US ?
              finish - QUEUEDPULSE_MINIMUM_PULSE_US : 0u;
        }
        if(keep_width) {
          end_delta = start_delta + width;
        }
        BREAK_IF(end_delta <= limit && end_delta > start_delta &&
            end_delta - start_delta >= QUEUEDPULSE_MINIMUM_PULSE_US);
        if(gap == NULL || (!keep_width && end_delta <= finish)) {
          return keep_width ? E_PARAM : E_OK;
        }
      }
      previous = gap;
      begin = finish;
      gap = gap->out_seq_next;
    }
    BREAK_IF(err != E_OK);

    waiting = start_delta != 0u && !(previous != NULL &&
        start_delta == queuedpulses_remaining(previous->pulse_deadline, now) &&
        previous->value_on == value_on);
    reuse_end = gap != NULL && end_delta == finish;

    free = ~queuedpulse_ctx.queue.entries_bitmap;

    if(waiting) {
      BREAK_IF_ACTION(free == 0u, err = E_OVERFLOW);
      index = POSITION_VAL(free);
      first = &queuedpulse_ctx.queue.entries[index];
      used = 1u << index;
      free &= ~used;
    }

    if(reuse_end) {
      last = gap;
    } else {
      BREAK_IF_ACTION(free == 0u, err = E_OVERFLOW);
      index = POSITION_VAL(free);
      last = &queuedpulse_ctx.queue.entries[index];
      used |= 1u << index;
    }

    if(start_delta == 0u && out->value_cur != value_on) {
      err = output_set_value(out->id, value_on);
      BREAK_IF(err != E_OK);
      out->value_cur = value_on;
    }

    if(!reuse_end) {
      last->output_assigned = out;
      last->pulse_deadline = time_add(now, end_delta);
      last->out_seq_next = gap;
    }

    last->value_on = value_on;
    if(waiting) {
      first->output_assigned = out;
      first->pulse_deadline = time_add(now, start_delta);
      first->value_on = out->value_off;
      first->out_seq_next = last;
    } else {
      first = last;
    }

    if(previous != NULL) {
      previous->out_seq_next = first;
    } else {
      out->queue_entry = first;
    }
    if(gap == NULL) {
      out->queue_tail = last;
    }
    if(waiting || !reuse_end) {
      queuedpulses_insert_pulse(timer, previous, first, reuse_end ? first : last, now);
    }

    queuedpulse_ctx.queue.entries_bitmap |= used;

    if(timer->entry_assigned != old_head) {
      queuedpulses_internal_tim_disable(timer);
      queuedpulses_internal_tim_enable(timer,
          queuedpulses_remaining(timer->entry_assigned->pulse_deadline, time_now_us()));
    }

  } while(0);

  return err;
}

OPTIMIZE_SIZE
ITCM_FUNC __attribute__((noinline)) static error_t queuedpulses_schedule_locked(queuedpulse_output_t *out,
    time_us_t start, time_us_t end, output_value_t value_on, bool keep_width,
    time_us_t now, time_delta_us_t width)
{
  queuedpulse_timer_t *timer;
  queuedpulse_entry_t *tail, *first, *last;
  time_delta_us_t lead, end_delta, tail_delta;
  const time_delta_us_t max_delay = time_mask_us() >> 1u;
  uint32_t free, first_id, last_id, used, index;
  bool waiting;
  error_t err = E_OK;
  output_id_t output = out->id;

  do {
    if(out->queue_entry == NULL && queuedpulses_remaining(start, now) != 0u &&
        out->value_cur != out->value_off) {
      err = output_set_value(output, out->value_off);
      BREAK_IF(err != E_OK);
      out->value_cur = out->value_off;
      now = time_now_us();
    }

    lead = queuedpulses_remaining(start, now);
    end_delta = queuedpulses_remaining(end, now);

    if(keep_width) {
      end_delta = lead + width;
    } else {
      BREAK_IF(end_delta == 0u);
    }

    tail = out->queue_tail;
    if(tail != NULL) {
      tail_delta = queuedpulses_remaining(tail->pulse_deadline, now);

      if(tail_delta != 0u && tail_delta >= lead) {
        lead = tail_delta;
        if(keep_width) {
          end_delta = lead + width;
        } else {
          lead += QUEUEDPULSE_MINIMUM_PULSE_US;
        }
      }
    }

    BREAK_IF_ACTION(end_delta > max_delay, err = E_PARAM);
    BREAK_IF(end_delta <= lead || end_delta - lead < QUEUEDPULSE_MINIMUM_PULSE_US);

    start = time_add(now, lead);
    end = time_add(now, end_delta);

    waiting = lead != 0u && !(tail != NULL && start == tail->pulse_deadline &&
        tail->value_on == value_on);

    free = ~queuedpulse_ctx.queue.entries_bitmap;
    BREAK_IF_ACTION(free == 0u, err = E_OVERFLOW);
    first_id = POSITION_VAL(free);
    used = 1u << first_id;
    last_id = first_id;
    if(waiting) {
      free &= ~used;
      BREAK_IF_ACTION(free == 0u, err = E_OVERFLOW);
      last_id = POSITION_VAL(free);
      used |= 1u << last_id;
    }
    first = &queuedpulse_ctx.queue.entries[first_id];
    last = &queuedpulse_ctx.queue.entries[last_id];
    timer = out->timer;
    if(timer == NULL) {
      index = POSITION_VAL(queuedpulse_ctx.timers_free);
      if(index >= queuedpulse_ctx.timers_count) {
        index = queuedpulse_ctx.timer_index_next;
      }
      timer = &queuedpulse_ctx.timers[index];
    }

    if(out->queue_entry == NULL) {
      output_value_t value = waiting ? out->value_off : value_on;
      if(out->value_cur != value) {
        err = output_set_value(output, value);
        BREAK_IF(err != E_OK);
        out->value_cur = value;
      }
    }

    last->output_assigned = out;
    last->pulse_deadline = end;
    last->value_on = value_on;
    last->out_seq_next = NULL;
    if(waiting) {
      first->output_assigned = out;
      first->pulse_deadline = start;
      first->value_on = out->value_off;
      first->out_seq_next = last;
    }

    queuedpulses_insert_pulse(timer, tail, first, last, now);
    if(tail != NULL) {
      tail->out_seq_next = first;
    } else {
      out->queue_entry = first;
    }

    out->queue_tail = last;
    out->timer = timer;

    queuedpulse_ctx.queue.entries_bitmap |= used;
    if((queuedpulse_ctx.timers_free & timer->mask) == 0u && tail == NULL) {
      queuedpulse_ctx.timer_index_next = __builtin_ctz(timer->mask) + 1u;
      if(queuedpulse_ctx.timer_index_next >= queuedpulse_ctx.timers_count) {
        queuedpulse_ctx.timer_index_next = 0u;
      }
    }
    queuedpulse_ctx.timers_free &= ~timer->mask;
    if(timer->entry_assigned == first) {
      queuedpulses_internal_tim_disable(timer);
      queuedpulses_internal_tim_enable(timer, queuedpulses_remaining(first->pulse_deadline, time_now_us()));
    }
  } while(0);

  return err;
}

OPTIMIZE_SIZE
STATIC_INLINE void queuedpulses_prepare_pulse(queuedpulse_output_t *out, time_us_t start, time_us_t end,
    output_value_t value_on, queuedpulse_entry_t *first, queuedpulse_entry_t *last)
{
  first->output_assigned = last->output_assigned = out;
  first->pulse_deadline = start;
  first->value_on = out->value_off;
  first->out_seq_next = last;
  last->pulse_deadline = end;
  last->value_on = value_on;
  last->out_seq_next = NULL;
}

OPTIMIZE_SIZE
ITCM_FUNC __attribute__((noinline)) static error_t queuedpulses_schedule_slow(output_id_t output,
    time_us_t start, time_us_t end, output_value_t value_on, bool keep_width, uint32_t prim)
{
  const time_delta_us_t max_delay = time_mask_us() >> 1u;
  const time_delta_us_t width = time_diff(end, start);
  queuedpulse_output_t *out = &queuedpulse_ctx.outputs[output];
  time_us_t now;
  time_delta_us_t lead;
  error_t err = E_OK;

  RETURN_IF_ACTION(width > max_delay, E_PARAM, __set_PRIMASK(prim));
  RETURN_IF_ACTION(queuedpulse_ctx.timers_count == 0u, E_NOTRDY, __set_PRIMASK(prim));
  now = time_now_us();
  lead = time_diff(start, now);

  if(lead <= max_delay && lead + width > max_delay) {
    err = E_PARAM;
  } else {
    uint32_t free = ~queuedpulse_ctx.queue.entries_bitmap;
    uint32_t rest = free & (free - 1u);
    queuedpulse_entry_t *tail = out->queue_tail;
    time_delta_us_t tail_delta = tail != NULL ? queuedpulses_remaining(tail->pulse_deadline, now) : 0u;

    lead = lead <= max_delay ? lead : 0u;
    if(tail_delta > lead) {
      time_delta_us_t end_delta = keep_width ? lead + width : queuedpulses_remaining(end, now);
      if(end_delta != 0u) {
        err = queuedpulses_schedule_gap_locked(out, lead, end_delta, value_on, keep_width, now, width);
      }
    } else if(lead != 0u && rest != 0u &&
        (tail == NULL ? out->value_cur == out->value_off : lead > tail_delta)) {
      queuedpulse_entry_t *first = &queuedpulse_ctx.queue.entries[__builtin_ctz(free)];
      queuedpulse_entry_t *last = &queuedpulse_ctx.queue.entries[__builtin_ctz(rest)];
      queuedpulse_timer_t *timer = out->timer;
      bool idle = false;

      if(timer == NULL) {
        uint32_t index = POSITION_VAL(queuedpulse_ctx.timers_free);
        idle = index < queuedpulse_ctx.timers_count;
        if(!idle) {
          index = queuedpulse_ctx.timer_index_next;
          queuedpulse_ctx.timer_index_next = (index + 1u == queuedpulse_ctx.timers_count) ? 0u : index + 1u;
        }
        timer = &queuedpulse_ctx.timers[index];
        out->timer = timer;
        out->queue_entry = first;
      } else {
        tail->out_seq_next = first;
        start &= time_mask_us();
        end &= time_mask_us();
      }

      queuedpulses_prepare_pulse(out, start, end, value_on, first, last);
      out->queue_tail = last;
      queuedpulse_ctx.queue.entries_bitmap = ~(rest & (rest - 1u));
      queuedpulse_ctx.timers_free &= ~timer->mask;

      if(idle) {
        first->next = last;
        last->next = NULL;
        timer->entry_assigned = first;
        timer->entry_tail = last;
      } else {
        queuedpulses_insert_pulse(timer, tail, first, last, now);
      }
      if(timer->entry_assigned == first) {
        if(!idle) {
          queuedpulses_internal_tim_disable(timer);
        }
        queuedpulses_internal_tim_enable(timer, queuedpulses_remaining(start, time_now_us()));
      }
    } else {
      err = queuedpulses_schedule_locked(out, start, end, value_on, keep_width, now, width);
    }
  }

  __set_PRIMASK(prim);
  return err;
}

OPTIMIZE_SIZE
ITCM_FUNC error_t queuedpulses_schedule(output_id_t output, time_us_t start, time_us_t end,
    output_value_t value_on, bool keep_width)
{
  const time_delta_us_t max_delay = time_mask_us() >> 1u;
  time_delta_us_t width = time_diff(end, start);
  queuedpulse_output_t *out;
  queuedpulse_timer_t *timer;
  queuedpulse_entry_t *first, *last;
  time_delta_us_t lead;
  uint32_t prim, occupied, free, timers, index, pairs;

  RETURN_IF(width < QUEUEDPULSE_MINIMUM_PULSE_US, E_OK);
  RETURN_IF((uint32_t)output >= OUTPUTS_CHS_MAX, E_PARAM);

  out = &queuedpulse_ctx.outputs[output];
  prim = EnterCritical();
  timers = queuedpulse_ctx.timers_free;
  occupied = queuedpulse_ctx.queue.entries_bitmap;
  free = ~occupied;
  pairs = free & (free >> 1u);

  if(timers != 0u && pairs != 0u && out->timer == NULL && out->value_cur == out->value_off) {
    timer = &queuedpulse_ctx.timers[__builtin_ctz(timers)];
    index = __builtin_ctz(pairs);
    first = &queuedpulse_ctx.queue.entries[index];
    last = first + 1;

    lead = time_diff(start, time_now_us());
    if(lead != 0u && lead + width <= max_delay) {
      // A pending IRQ can only observe the queue after it has been published.
      queuedpulses_internal_tim_enable(timer, lead);
      queuedpulses_prepare_pulse(out, start, end, value_on, first, last);
      first->next = last;
      last->next = NULL;
      timer->entry_assigned = first;
      timer->entry_tail = last;
      out->queue_entry = first;
      out->queue_tail = last;
      out->timer = timer;
      queuedpulse_ctx.queue.entries_bitmap = occupied | (3u << index);
      queuedpulse_ctx.timers_free = timers & (timers - 1u);
      __set_PRIMASK(prim);
      return E_OK;
    }
  }

  return queuedpulses_schedule_slow(output, start, end, value_on, keep_width, prim);
}

ITCM_FUNC error_t queuedpulses_enqueue_ex( output_id_t output, time_us_t deadline, output_value_t value_on)
{
  error_t err = E_OK;
  queuedpulse_output_t *out;
  queuedpulse_entry_t *entry;
  queuedpulse_entry_t *current;
  queuedpulse_entry_t *previous;
  queuedpulse_entry_t *previous_seq;
  queuedpulse_timer_t *timer;
  uint32_t index, prim;
  time_us_t now;
  time_delta_us_t delta;
  time_delta_us_t remaining;
  const time_us_t time_mask_2 = time_mask_us() >> 1u;
  bool timer_immediate_change;

  do {
    BREAK_IF_ACTION(output < 0 || output >= OUTPUTS_CHS_MAX, err = E_PARAM);
    BREAK_IF_ACTION(queuedpulse_ctx.timers_count == 0, err = E_NOTRDY);

    out = &queuedpulse_ctx.outputs[output];

    prim = EnterCritical();

    now = time_now_us();
    delta = time_diff(deadline, now);

    if(delta < QUEUEDPULSE_MINIMUM_PULSE_US || delta > time_mask_2) {
      err = output_set_value(out->id, out->value_off);
      out->value_cur = out->value_off;
      ExitCritical(prim);
      break;
    }

    BREAK_IF_ACTION(queuedpulse_ctx.queue.entries_bitmap == QUEUEDPULSE_ENTRIES_BITMAP_MAX, (ExitCritical(prim), err = E_OVERFLOW));

    index = POSITION_VAL(~queuedpulse_ctx.queue.entries_bitmap);
    BREAK_IF_ACTION(index >= QUEUEDPULSE_QUEUE_ENTRIES, (ExitCritical(prim), err = E_FAULT));

    entry = &queuedpulse_ctx.queue.entries[index];
    timer = out->timer;

    if(timer == NULL) {
      index = POSITION_VAL(queuedpulse_ctx.timers_free);

      if(index < queuedpulse_ctx.timers_count) {
        timer = &queuedpulse_ctx.timers[index];
      } else {
        index = queuedpulse_ctx.timer_index_next;
        timer = &queuedpulse_ctx.timers[index];

        if(++index >= queuedpulse_ctx.timers_count) {
          index = 0;
        }

        queuedpulse_ctx.timer_index_next = index;
      }
    }
    previous = NULL;
    previous_seq = NULL;
    current = timer->entry_assigned;

    while(current != NULL) {
      remaining = time_diff(current->pulse_deadline, now);

      if(remaining > time_mask_2) {
        remaining = 0u;
      }

      BREAK_IF(remaining > delta);

      if(current->output_assigned == out) {
        previous_seq = current;
      }

      previous = current;
      current = current->next;
    }

    entry->pulse_deadline = deadline;
    entry->output_assigned = out;
    entry->value_on = value_on;
    entry->next = current;
    if(current == NULL) {
      timer->entry_tail = entry;
    }

    if(previous_seq != NULL) {
      entry->out_seq_next = previous_seq->out_seq_next;
      previous_seq->out_seq_next = entry;
    } else {
      entry->out_seq_next = out->queue_entry;
      out->queue_entry = entry;

      if(out->value_cur != value_on) {
        err = output_set_value(out->id, value_on);
        out->value_cur = value_on;
      }
    }

    if(entry->out_seq_next == NULL) {
      out->queue_tail = entry;
    }

    timer_immediate_change = previous == NULL;
    if(previous != NULL) {
      previous->next = entry;
    } else {
      timer->entry_assigned = entry;
    }

    out->timer = timer;

    queuedpulse_ctx.queue.entries_bitmap |= entry->mask;
    queuedpulse_ctx.timers_free &= ~timer->mask;

    if(timer_immediate_change) {
      queuedpulses_internal_tim_disable(timer);

      now = time_now_us();
      remaining = time_diff(deadline, now);
      if(remaining > time_mask_2) {
        remaining = 0u;
      }

      queuedpulses_internal_tim_enable(timer, remaining);
    }

    ExitCritical(prim);

  } while(0);

  return err;
}

ITCM_FUNC error_t queuedpulses_reset_output(output_id_t output)
{
  error_t err;
  queuedpulse_output_t *out;
  queuedpulse_timer_t *timer;
  queuedpulse_entry_t *entry;
  queuedpulse_entry_t **link;
  queuedpulse_entry_t *tail;
  uint32_t prim;
  bool head_removed = false;
  time_delta_us_t remaining;
  const time_us_t time_mask_2 = time_mask_us() >> 1u;

  if(output < 0 || output >= OUTPUTS_CHS_MAX) {
    return E_PARAM;
  }

  prim = EnterCritical();
  out = &queuedpulse_ctx.outputs[output];
  timer = out->timer;

  if(timer != NULL) {
    if(timer->entry_assigned->output_assigned == out) {
      head_removed = true;
      queuedpulses_internal_tim_disable(timer);
    }

    tail = NULL;
    link = &timer->entry_assigned;
    while((entry = *link) != NULL) {
      if(entry->output_assigned == out) {
        *link = entry->next;

        queuedpulse_ctx.queue.entries_bitmap &= ~entry->mask;
        entry->next = NULL;
        entry->out_seq_next = NULL;
        entry->output_assigned = NULL;
        entry->pulse_deadline = 0u;
        entry->value_on = 0u;
      } else {
        tail = entry;
        link = &entry->next;
      }
    }
    timer->entry_tail = tail;

    if(head_removed) {
      entry = timer->entry_assigned;
      if(entry != NULL) {
        remaining = time_diff(entry->pulse_deadline, time_now_us());
        if(remaining > time_mask_2) {
          remaining = 0u;
        }

        queuedpulses_internal_tim_enable(timer, remaining);
      } else {
        queuedpulse_ctx.timers_free |= timer->mask;
      }
    }
  }

  out->queue_entry = NULL;
  out->queue_tail = NULL;
  out->timer = NULL;
  err = output_set_value(out->id, out->value_off);
  out->value_cur = out->value_off;

  ExitCritical(prim);

  return err;
}

ITCM_FUNC error_t queuedpulses_reset_all(void)
{
  error_t err = E_OK;
  error_t err_tmp;
  queuedpulse_output_t *out;
  queuedpulse_timer_t *timer;
  queuedpulse_entry_t *entry;
  uint32_t prim;

  prim = EnterCritical();

  for(int i = 0; i < OUTPUTS_CHS_MAX; i++) {
    out = &queuedpulse_ctx.outputs[i];
    out->queue_entry = NULL;
    out->queue_tail = NULL;
    out->timer = NULL;

    err_tmp = output_set_value(out->id, out->value_off);
    out->value_cur = out->value_off;
    if(err_tmp != E_OK) {
      err = err_tmp;
    }
  }

  for(int i = 0; i < queuedpulse_ctx.timers_count; i++) {
    timer = &queuedpulse_ctx.timers[i];
    timer->entry_assigned = NULL;
    timer->entry_tail = NULL;
    queuedpulses_internal_tim_disable(timer);
  }

  for(int i = 0; i < QUEUEDPULSE_QUEUE_ENTRIES; i++) {
    entry = &queuedpulse_ctx.queue.entries[i];
    entry->next = NULL;
    entry->output_assigned = NULL;
    entry->out_seq_next = NULL;
    entry->pulse_deadline = 0u;
    entry->value_on = 0u;
  }

  queuedpulse_ctx.queue.entries_bitmap = 0u;
  queuedpulse_ctx.timers_free = (1u << queuedpulse_ctx.timers_count) - 1u;

  ExitCritical(prim);

  return err;
}
