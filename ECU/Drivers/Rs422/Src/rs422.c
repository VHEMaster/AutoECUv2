/*
 * rs422.c
 *
 *  Created on: 16 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "rs422.h"
#include "rs422_private.h"
#include "compiler.h"

/* Called with interrupts masked; account for TC pending before the DMA IRQ runs. */
static uint32_t rs422_rx_snapshot(rs422_ctx_t *ctx, uint32_t *position)
{
  DMA_HandleTypeDef *hdma = ctx->init.handle->hdmarx;
  uint32_t size = ctx->init.buffer_rx_size;
  uint32_t wraps = ctx->rx_wrap_count;
  uint32_t remaining;
  bool pending;

  do {
    pending = __HAL_DMA_GET_FLAG(hdma, __HAL_DMA_GET_TC_FLAG_INDEX(hdma)) != 0u;
    remaining = __HAL_DMA_GET_COUNTER(hdma);
  } while(pending != (__HAL_DMA_GET_FLAG(hdma, __HAL_DMA_GET_TC_FLAG_INDEX(hdma)) != 0u));

  if(pending || remaining == 0u) {
    wraps++;
  }
  *position = remaining == 0u ? 0u : size - remaining;
  return wraps * size + *position;
}

static void rs422_rx_reset_state(rs422_ctx_t *ctx)
{
  ctx->rx_wrap_count = 0u;
  ctx->rx_read_total = 0u;
  ctx->rx_read_pointer = 0u;
  ctx->rx_write_pointer = 0u;
  ctx->rx_generation++;
  ctx->rx_borrow_length = 0u;
}

static error_t rs422_rx_update(rs422_ctx_t *ctx, uint32_t *available)
{
  uint32_t position;
  uint32_t total = rs422_rx_snapshot(ctx, &position);

  ctx->rx_write_pointer = position;
  *available = total - ctx->rx_read_total;
  ctx->rx_high_watermark = MAX(ctx->rx_high_watermark, MIN(*available, ctx->init.buffer_rx_size));
  if(*available > ctx->init.buffer_rx_size) {
    ctx->rx_overruns++;
    ctx->rx_errors++;
    ctx->rx_read_total = total;
    ctx->rx_read_pointer = position;
    ctx->rx_borrow_length = 0u;
    *available = 0u;
    return E_OVERFLOW;
  }
  return E_OK;
}


static error_t rs422_init_validate(const rs422_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx->init.handle == NULL || ctx->init.buffer_rx == NULL ||
        ctx->init.buffer_tx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->init.buffer_tx_size < 2u || ctx->init.buffer_tx_size > UINT16_MAX,
        err = E_PARAM);
    BREAK_IF_ACTION(ctx->init.buffer_rx_size < 2u || ctx->init.buffer_rx_size > UINT16_MAX,
        err = E_PARAM);
    BREAK_IF_ACTION((ctx->init.buffer_rx_size & 1u) != 0u, err = E_PARAM);
  } while(0);

  return err;
}

static error_t rs422_register_callbacks(rs422_ctx_t *ctx)
{
  error_t err = E_OK;

#if (USE_HAL_UART_REGISTER_CALLBACKS == 1UL)
  HAL_StatusTypeDef status = HAL_OK;

  do {
    status = HAL_OK;
    if(ctx->init.tx_cplt_cb != NULL) {
      status |= HAL_UART_RegisterCallback(ctx->init.handle, HAL_UART_TX_COMPLETE_CB_ID, ctx->init.tx_cplt_cb);
    } else {
      err = E_PARAM;
      break;
    }
    if(ctx->init.rx_halfcplt_cb != NULL) {
      status |= HAL_UART_RegisterCallback(ctx->init.handle, HAL_UART_RX_HALFCOMPLETE_CB_ID, ctx->init.rx_halfcplt_cb);
    } else {
      err = E_PARAM;
      break;
    }
    if(ctx->init.rx_cplt_cb != NULL) {
      status |= HAL_UART_RegisterCallback(ctx->init.handle, HAL_UART_RX_COMPLETE_CB_ID, ctx->init.rx_cplt_cb);
    } else {
      err = E_PARAM;
      break;
    }
    if(ctx->init.error_cb != NULL) {
      status |= HAL_UART_RegisterCallback(ctx->init.handle, HAL_UART_ERROR_CB_ID, ctx->init.error_cb);
    } else {
      err = E_PARAM;
      break;
    }

    if(status != HAL_OK) {
      err = E_HAL;
      break;
    }
  } while(0);
#else
  UNUSED(ctx);
#endif /* USE_HAL_UART_REGISTER_CALLBACKS */

  return err;
}

error_t rs422_init(rs422_ctx_t *ctx, const rs422_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(rs422_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(rs422_init_ctx_t));

    err = rs422_init_validate(ctx);
    BREAK_IF(err != E_OK);

    err = rs422_register_callbacks(ctx);
    BREAK_IF(err != E_OK);

    ctx->initialized = true;


  } while(0);

  return err;
}

error_t rs422_configure(rs422_ctx_t *ctx, const rs422_config_t *config)
{
  error_t err = E_OK;
  HAL_StatusTypeDef status = HAL_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(rs422_config_t));
    }
    ctx->configured = false;

    (void)HAL_UART_Abort(ctx->init.handle);

    if(ctx->config.enabled) {
      ctx->init.handle->Init.BaudRate = ctx->config.baudrate;
      status = HAL_UART_Init(ctx->init.handle);
      BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);

      ctx->rx_half_size = ctx->init.buffer_rx_size >> 1;

      rs422_rx_reset_state(ctx);
      ctx->rx_overruns = 0u;
      ctx->rx_high_watermark = 0u;
      ATOMIC_STORE_RELAXED(ctx->tx_read_pointer, 0u);
      ATOMIC_STORE_RELAXED(ctx->tx_write_pointer, 0u);
      ATOMIC_STORE(ctx->tx_errcode, E_OK);
      ctx->tx_errors = false;
      ctx->rx_errors = false;
      ctx->tx_busy = false;

      status = HAL_UART_Receive_DMA(ctx->init.handle, ctx->init.buffer_rx, ctx->init.buffer_rx_size);
      BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);

      ctx->configured = true;
    }

  } while(0);

  return err;
}

error_t rs422_reset(rs422_ctx_t *ctx)
{
  error_t err = E_OK;
  HAL_StatusTypeDef status = HAL_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);

    (void)HAL_UART_Abort(ctx->init.handle);

    rs422_rx_reset_state(ctx);
    ctx->rx_overruns = 0u;
    ctx->rx_high_watermark = 0u;
    ATOMIC_STORE_RELAXED(ctx->tx_read_pointer, 0u);
    ATOMIC_STORE_RELAXED(ctx->tx_write_pointer, 0u);
    ATOMIC_STORE(ctx->tx_errcode, E_OK);
    ctx->tx_errors = 0;
    ctx->rx_errors = 0;
    ctx->tx_busy = false;

    status = HAL_UART_Receive_DMA(ctx->init.handle, ctx->init.buffer_rx, ctx->init.buffer_rx_size);
    BREAK_IF_ACTION(status != HAL_OK, err = E_HAL);

  } while(0);

  return err;
}

void rs422_loop_main(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    rs422_private_tx_process(ctx);

  } while(0);
}

void rs422_loop_slow(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    // TODO: is it anything to do here?

  } while(0);
}

void rs422_loop_comm(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    // TODO: is it anything to do here?

  } while(0);
}

void rs422_rx_cplt_irq(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    ctx->rx_wrap_count++;

  } while(0);
}

void rs422_rx_halfcplt_irq(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    /* TC counts full wraps; half-complete requires no bookkeeping. */

  } while(0);
}

void rs422_tx_cplt_irq(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    ATOMIC_STORE(ctx->tx_errcode, E_OK);

  } while(0);
}

void rs422_error_irq(rs422_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);

    ctx->rx_errors++;

    rs422_rx_reset_state(ctx);
    (void)HAL_UART_Receive_DMA(ctx->init.handle, ctx->init.buffer_rx, ctx->init.buffer_rx_size);

  } while(0);
}

error_t rs422_tx(rs422_ctx_t *ctx, const void *buffer, uint32_t length)
{
  return rs422_private_tx_write(ctx, buffer, length);
}

error_t rs422_rx(rs422_ctx_t *ctx, void *buffer, uint32_t *p_length)
{
  error_t err = E_OK;
  const void *span;
  uint32_t capacity;
  uint32_t length;
  uint32_t copied = 0u;

  RETURN_IF(ctx == NULL || p_length == NULL, E_PARAM);
  RETURN_IF(*p_length > 0u && buffer == NULL, E_PARAM);

  capacity = *p_length;
  *p_length = 0u;
  while(copied < capacity) {
    length = capacity - copied;
    err = rs422_rx_nocopy(ctx, &span, &length);
    BREAK_IF(err != E_OK || length == 0u);
    memcpy((uint8_t *)buffer + copied, span, length);
    err = rs422_rx_release(ctx, length);
    BREAK_IF(err != E_OK);
    copied += length;
  }
  if(err == E_OK) {
    *p_length = copied;
  }

  return err;
}

error_t rs422_rx_nocopy(rs422_ctx_t *ctx, const void **p_buffer, uint32_t *p_length)
{
  error_t err = E_OK;
  uint32_t prim;
  uint32_t capacity;
  uint32_t available;
  uint32_t length;

  RETURN_IF(ctx == NULL || p_buffer == NULL || p_length == NULL, E_PARAM);

  capacity = *p_length;
  *p_length = 0u;
  *p_buffer = NULL;

  prim = EnterCritical();
  do {
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    ctx->rx_borrow_length = 0u;
    err = rs422_rx_update(ctx, &available);
    BREAK_IF(err != E_OK);
    length = MIN(available, capacity);
    length = MIN(length, ctx->init.buffer_rx_size - ctx->rx_read_pointer);
    BREAK_IF(length == 0u);

    *p_buffer = (const uint8_t *)ctx->init.buffer_rx + ctx->rx_read_pointer;
    *p_length = length;
    ctx->rx_borrow_length = length;
    ctx->rx_borrow_generation = ctx->rx_generation;

  } while(0);
  ExitCritical(prim);

  return err;
}

error_t rs422_rx_release(rs422_ctx_t *ctx, uint32_t length)
{
  error_t err = E_OK;
  uint32_t prim;
  uint32_t available;

  RETURN_IF(ctx == NULL, E_PARAM);

  prim = EnterCritical();
  do {
    BREAK_IF_ACTION(ctx->configured == false || ctx->rx_borrow_generation != ctx->rx_generation, err = E_INVALACT);
    err = rs422_rx_update(ctx, &available);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(length > ctx->rx_borrow_length || length > available, err = E_PARAM);

    ctx->rx_read_total += length;
    ctx->rx_read_pointer += length;
    if(ctx->rx_read_pointer >= ctx->init.buffer_rx_size) {
      ctx->rx_read_pointer -= ctx->init.buffer_rx_size;
    }
    ctx->rx_borrow_length -= length;

  } while(0);
  ExitCritical(prim);

  return err;
}

void rs422_rx_discard(rs422_ctx_t *ctx)
{
  uint32_t prim;
  uint32_t position;

  if(ctx != NULL && ctx->configured) {
    prim = EnterCritical();
    ctx->rx_read_total = rs422_rx_snapshot(ctx, &position);
    ctx->rx_read_pointer = position;
    ctx->rx_write_pointer = position;
    ctx->rx_borrow_length = 0u;
    ExitCritical(prim);
  }
}
