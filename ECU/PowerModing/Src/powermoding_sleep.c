/*
 * powermoding_sleep.c
 *
 *  Created on: Dec 8, 2026
 */

#include "powermoding_sleep.h"
#include "powermoding.h"
#include "config_hw.h"
#include "config_ipc.h"
#include "config_ipc_sharedmemory.h"
#ifdef CORE_CM7
#include "config_devices.h"
#include "config_ignpower.h"
#include "middlelayer_spi.h"
#endif /* CORE_CM7 */
#ifdef CORE_CM4
#include "config_can.h"
#endif /* CORE_CM4 */

#define POWERMODING_SLEEP_PREPARE_TIMEOUT (500 * TIME_US_IN_MS)
#define POWERMODING_SLEEP_POLL_BUDGET     (2 * TIME_US_IN_MS)
#define POWERMODING_SLEEP_RESUME_PERIOD   (20 * TIME_US_IN_MS)

typedef struct {
    uint32_t request; // Even epoch; bit 0 requests sleep, clear bit 0 cancels it.
    uint32_t poll_period;
    uint32_t ready;
    uint32_t completed;
    uint32_t wakeup;
    uint32_t failed;
}powermoding_sleep_shared_t;

typedef struct {
    powermoding_sleep_shared_t *shared;
    uint32_t epoch;
    bool quiesced;
    bool sleeping;
#ifdef CORE_CM7
    uint32_t poll_pending;
    bool wakeup_received;
    time_us_t prepare_timestamp;
    time_us_t poll_timestamp;
#endif /* CORE_CM7 */
#ifdef CORE_CM4
    bool resume_pending;
    time_us_t resume_timestamp;
#endif /* CORE_CM4 */
}powermoding_sleep_ctx_t;

static powermoding_sleep_ctx_t powermoding_sleep_ctx = {0};

_Static_assert(sizeof(powermoding_sleep_shared_t) <= ECU_IPC_SHAREDMEMORY_BUFFER_SIZE_2, "PowerModing IPC capacity");

error_t powermoding_sleep_init(void)
{
  error_t err = E_OK;
  ipc_sharedmemory_ctx_t *ipc;
  void *buffer;
  uint32_t bytes;
  powermoding_sleep_ctx_t *ctx = &powermoding_sleep_ctx;

  do {
    err = ecu_ipc_get_sharedmemory_ctx(ECU_IPC_SHAREDMEMORY_2, &ipc);
    BREAK_IF(err != E_OK);

    err = ipc_sharedmemory_get_buffer(ipc, &buffer, &bytes);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(bytes < sizeof(powermoding_sleep_shared_t), err = E_OVERFLOW);

    memset(ctx, 0, sizeof(*ctx));
    ctx->shared = buffer;
#ifdef CORE_CM7
    memset(ctx->shared, 0, sizeof(*ctx->shared));
    __DMB();
#endif /* CORE_CM7 */
  } while(0);

  return err;
}

bool powermoding_is_quiesced(void)
{
  return ATOMIC_LOAD(powermoding_sleep_ctx.quiesced);
}

#ifdef CORE_CM7
static void powermoding_sleep_poll_inputs(powermoding_sleep_ctx_t *ctx)
{
  l9966_ctx_t *flexio;

  if(ctx->poll_pending == 0) {
    return;
  }

  middlelayer_spi_loop_fast();

  for(ecu_device_flexio_t i = 0; i < ECU_DEVICE_FLEXIO_MAX; i++) {
    if((ctx->poll_pending & (1u << i)) != 0) {
      if(ecu_devices_get_flexio_ctx(i, &flexio) != E_OK || !flexio->ready) {
        ctx->poll_pending &= ~(1u << i);
      } else {
        l9966_loop_fast(flexio);
        if(flexio->process_fsm == L9966_PROCESS_RESET && !flexio->spi_busy) {
          ctx->poll_pending &= ~(1u << i);
        }
      }
    }
  }

  if(time_diff(time_now_us(), ctx->poll_timestamp) >= POWERMODING_SLEEP_POLL_BUDGET) {
    ctx->poll_pending = 0;
  }
  if(ctx->poll_pending == 0) {
    ecu_modules_ignpower_sleep_poll();
  }
}

static bool powermoding_sleep_poll_pending(powermoding_sleep_ctx_t *ctx)
{
  l9966_ctx_t *flexio;
  spi_state_t state;

  for(ecu_device_flexio_t i = 0; i < ECU_DEVICE_FLEXIO_MAX; i++) {
    if((ctx->poll_pending & (1u << i)) != 0 &&
        ecu_devices_get_flexio_ctx(i, &flexio) == E_OK && flexio->ready) {
      state = flexio->init.spi_slave->spi->state;
      if(!flexio->spi_busy || state == SPI_STATE_DONE || state == SPI_STATE_ERROR) {
        return true;
      }
    }
  }

  return false;
}

static bool powermoding_sleep_loop_cm7(powermoding_sleep_ctx_t *ctx)
{
  ecu_powermoding_ctx_t *powermoding;
  powermoding_sleep_shared_t *shared = ctx->shared;
  bool ready;
  uint32_t prim;
  time_us_t now = time_now_us();

  if(powermoding_get_ctx(&powermoding) != E_OK) {
    return false;
  }

  if(!ctx->quiesced) {
    if(!powermoding->configured || !powermoding_shutdown_requested() ||
        powermoding->config->shutdown_strategy != POWERMODING_SHUTDOWN_SLEEP) {
      return false;
    }
    if(ecu_modules_ignpower_shutdown_ready(&ready) != E_OK || !ready) {
      return false;
    }

    prim = EnterCritical();
    if(powermoding_shutdown_requested()) {
      ctx->epoch += 2u;
      if(ctx->epoch == 0) {
        ctx->epoch = 2u;
      }
      ctx->wakeup_received = false;
      ctx->prepare_timestamp = now;
      ctx->poll_timestamp = now;
      ctx->poll_pending = (1u << ECU_DEVICE_FLEXIO_MAX) - 1u;
      ATOMIC_STORE(ctx->quiesced, true);
      ATOMIC_STORE(shared->poll_period, powermoding->config->sleep_poll_period);
      ATOMIC_STORE(shared->request, ctx->epoch | 1u);
      ecu_config_sleep_notify();
    }
    ExitCritical(prim);
  }

  if(!ctx->quiesced) {
    return false;
  }

  ecu_config_iwgd_refresh();
  if(!ctx->sleeping) {
    ecu_ipc_loop();
  }
  if(ecu_config_sleep_poll() || (!ctx->sleeping &&
      time_diff(now, ctx->poll_timestamp) >= ATOMIC_LOAD(shared->poll_period))) {
    ctx->poll_timestamp = now;
    ctx->poll_pending = (1u << ECU_DEVICE_FLEXIO_MAX) - 1u;
  }
  powermoding_sleep_poll_inputs(ctx);

  if(!ctx->wakeup_received && (ATOMIC_LOAD(shared->wakeup) == ctx->epoch ||
      ATOMIC_LOAD(shared->failed) == ctx->epoch ||
      (!ctx->sleeping && time_diff(now, ctx->prepare_timestamp) >= POWERMODING_SLEEP_PREPARE_TIMEOUT))) {
    ctx->wakeup_received = true;
    powermoding_wakeup();
  }

  if(!powermoding->configured || !powermoding_shutdown_requested() ||
      powermoding->config->shutdown_strategy != POWERMODING_SHUTDOWN_SLEEP) {
    if(ctx->sleeping) {
      ecu_config_sleep_exit();
      ctx->sleeping = false;
    }
    if(ATOMIC_LOAD(shared->request) != ctx->epoch) {
      ATOMIC_STORE(shared->request, ctx->epoch);
      ecu_config_sleep_notify();
    }
    if(ATOMIC_LOAD(shared->completed) == ctx->epoch) {
      if(!ctx->wakeup_received && ATOMIC_LOAD(shared->wakeup) == ctx->epoch) {
        ctx->wakeup_received = true;
        powermoding_wakeup();
      }
      ATOMIC_STORE(ctx->quiesced, false);
      return false;
    }
    return true;
  }

  if(!ctx->sleeping && ATOMIC_LOAD(shared->ready) == ctx->epoch) {
    prim = EnterCritical();
    if(powermoding_shutdown_requested() && ATOMIC_LOAD(shared->wakeup) != ctx->epoch) {
      ecu_config_sleep_enter(powermoding->config->sleep_poll_period);
      ctx->sleeping = true;
    }
    ExitCritical(prim);
  }

  if(ctx->sleeping) {
    prim = EnterCritical();
    if(ecu_config_sleep_poll()) {
      ctx->poll_timestamp = time_now_us();
      ctx->poll_pending = (1u << ECU_DEVICE_FLEXIO_MAX) - 1u;
    } else if(powermoding_shutdown_requested() &&
        ATOMIC_LOAD(shared->wakeup) != ctx->epoch && !powermoding_sleep_poll_pending(ctx)) {
      ecu_config_sleep_wait();
    }
    ExitCritical(prim);
  }

  return true;
}
#endif /* CORE_CM7 */

#ifdef CORE_CM4
static bool powermoding_sleep_loop_cm4(powermoding_sleep_ctx_t *ctx)
{
  error_t err;
  powermoding_sleep_shared_t *shared = ctx->shared;
  uint32_t request = ATOMIC_LOAD(shared->request);
  uint32_t epoch = request & ~1u;
  uint32_t prim;
  time_us_t now = time_now_us();

  if(epoch == 0) {
    return false;
  }

  ecu_config_iwgd_refresh();

  if((request & 1u) == 0) {
    if(ctx->quiesced || (ctx->resume_pending &&
        time_diff(now, ctx->resume_timestamp) >= POWERMODING_SLEEP_RESUME_PERIOD)) {
      if(ctx->sleeping) {
        ecu_config_sleep_exit();
        ctx->sleeping = false;
      }
      prim = EnterCritical();
      if(ecu_comm_can_sleep_wakeup_pending()) {
        ATOMIC_STORE(shared->wakeup, epoch);
      }
      err = ecu_comm_can_sleep_resume();
      ExitCritical(prim);
      ctx->resume_pending = err != E_OK;
      ctx->resume_timestamp = now;
      if(err != E_OK) {
        ATOMIC_STORE(shared->failed, epoch);
        ecu_config_sleep_notify();
      }
      ATOMIC_STORE(ctx->quiesced, false);
    }
    if(ATOMIC_LOAD(shared->completed) != epoch) {
      ATOMIC_STORE(shared->completed, epoch);
      ecu_config_sleep_notify();
    }
    return false;
  }

  ATOMIC_STORE(ctx->quiesced, true);
  ctx->epoch = epoch;

  if(ctx->resume_pending) {
    ATOMIC_STORE(shared->failed, epoch);
    ecu_config_sleep_notify();
    return true;
  }

  if(!ctx->sleeping) {
    ecu_ipc_loop();
    err = ecu_comm_can_sleep_prepare();
    if(err == E_AGAIN) {
      return true;
    }
    if(err != E_OK) {
      ATOMIC_STORE(shared->failed, epoch);
      ecu_config_sleep_notify();
      return true;
    }
    prim = EnterCritical();
    if(ATOMIC_LOAD(shared->request) == (epoch | 1u)) {
      ecu_config_sleep_enter(ATOMIC_LOAD(shared->poll_period));
      ctx->sleeping = true;
      ATOMIC_STORE(shared->ready, epoch);
      ecu_config_sleep_notify();
    }
    ExitCritical(prim);
  }

  if(ecu_comm_can_sleep_wakeup_pending()) {
    if(ATOMIC_LOAD(shared->wakeup) != epoch) {
      ATOMIC_STORE(shared->wakeup, epoch);
      ecu_config_sleep_notify();
    }
  }

  if(ctx->sleeping) {
    prim = EnterCritical();
    if(ATOMIC_LOAD(shared->request) == (epoch | 1u) && !ecu_comm_can_sleep_wakeup_pending()) {
      ecu_config_sleep_wait();
    }
    ExitCritical(prim);
  }

  return true;
}
#endif /* CORE_CM4 */

bool powermoding_sleep_loop(void)
{
  powermoding_sleep_ctx_t *ctx = &powermoding_sleep_ctx;

  if(ctx->shared == NULL) {
    return false;
  }

#ifdef CORE_CM7
  return powermoding_sleep_loop_cm7(ctx);
#else /* CORE_CM4 */
  return powermoding_sleep_loop_cm4(ctx);
#endif /* CORE_CM7 */
}
