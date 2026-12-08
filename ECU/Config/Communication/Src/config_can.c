/*
 * config_can.c
 *
 *  Created on: Oct 19, 2025
 *      Author: VHEMaster
 */

#include "config_can.h"
#include "config_extern.h"
#include "common.h"

#ifdef CORE_CM7
#include "config_comm_rpc.h"
#endif /* CORE_CM7 */
#ifdef CORE_CM4
#include "config_ipc_rpc_executor.h"
#include "ipc_rpc_pack.h"
#endif /* CORE_CM4 */

typedef struct ecu_comm_can_ctx_tag ecu_comm_can_ctx_t;
#ifdef CORE_CM4

static void ecu_comm_can_rx_callback(can_ctx_t *ctx, const can_message_t *message, void *usrdata);
static void ecu_comm_can_err_callback(can_ctx_t *ctx, void *usrdata);

static error_t ecu_comm_can_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_can_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_can_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_can_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_can_rpc_executor_transmit_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_can_rpc_executor_transmit_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_can_rpc_executor_receive_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_can_rpc_executor_receive_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_can_rpc_executor_receive_pack(uint32_t arg_index, void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);

#endif /* CORE_CM4 */

typedef struct {
    uint32_t msg_id_start;
    uint32_t msg_id_end;
    ecu_comm_can_t instance;
    ecu_comm_can_ctx_t *ctx;
    void *func;
    void *usrdata;
}ecu_comm_can_callback_usrdata_t;

typedef struct ecu_comm_can_ctx_tag {
#ifdef CORE_CM7
  const can_config_t *config_default;
#endif /* CORE_CM7 */
#ifdef CORE_CM4
  can_init_ctx_t init;
  can_ctx_t *ctx;

  uint32_t rx_callbacks_count;
  uint32_t err_callbacks_count;
  ecu_comm_can_callback_usrdata_t rx_callbacks[CAN_RX_CB_MAX];
  ecu_comm_can_callback_usrdata_t err_callbacks[CAN_ERR_CB_MAX];

  ecu_comm_instance_t rpc_instance;
  const void *rpc_pointer;
  can_message_t rpc_message;
#endif /* CORE_CM4 */

#ifdef CORE_CM7
  ecu_comm_rpc_ctx_t rpc_configure;
  ecu_comm_rpc_ctx_t rpc_reset;
  ecu_comm_rpc_ctx_t rpc_transmit;
  ecu_comm_rpc_ctx_t rpc_receive;
#endif /* CORE_CM7 */

}ecu_comm_can_ctx_t;

#ifdef CORE_CM7
static const can_config_t ecu_comm_can_default_config[ECU_COMM_CAN_MAX] = {
  [ECU_COMM_CAN_1] = {
    .fdcan_supported = true,
    .baudrate = CAN_BAUDRATE_500KBPS,
    .baudrate_brs = CAN_BAUDRATE_1MBPS,
    .brs_threshold = 12,
    .wakeup = {
        .enabled = false,
        .id = 0u,
        .mask = 0x7FFu,
    },
    .global_filter = {
        .reject_remote_std = true,
        .reject_remote_ext = true,
        .reject_non_matching_std = true,
        .reject_non_matching_ext = true,
        .non_matching_std_fifo = CAN_FIFO_0,
        .non_matching_ext_fifo = CAN_FIFO_0,
    },
    .filter_config = {
      {
        .id_type = FDCAN_STANDARD_ID,
        .filter_type = FDCAN_FILTER_DUAL,
        .filter_config = FDCAN_FILTER_TO_RXFIFO0,
        .id1_filter = 0x7DF,
        .id2_mask = 0x7E0,
        .rx_buffer_index = 0,
      },
    },
  },
};

static const bool ecu_comm_can_enabled_default[ECU_COMM_CAN_MAX] = {
    [ECU_COMM_CAN_1] = true,
};
#endif /* CORE_CM7 */

static RAM_SECTION ecu_comm_can_ctx_t ecu_comm_can_ctx[ECU_COMM_CAN_MAX] = {
    [ECU_COMM_CAN_1] = {
#ifdef CORE_CM4
      .init = {
          .handle = &hfdcan1,
          .lbk_pin = { .port = FDCAN1_LBK_GPIO_Port, .pin = FDCAN1_LBK_Pin },
      },
#endif /* CORE_CM4 */
#ifdef CORE_CM7
      .config_default = &ecu_comm_can_default_config[ECU_COMM_CAN_1],
#endif /* CORE_CM7 */
    },
};

#ifdef CORE_CM4
#if (USE_HAL_FDCAN_REGISTER_CALLBACKS == 1UL)

#define ECU_CONFIG_CAN_1ARG_CB(interface, type)  \
static void ecu_config_can_##interface##_##type##_cb(CAN_HANDLE_TYPE *hcan)   \
{                                                         \
  can_ctx_t *can = ecu_comm_can_ctx[interface].ctx;            \
  if(can != NULL) {                                       \
    can_##type##_irq(can);                                \
  }                                                       \
}

#define ECU_CONFIG_CAN_2ARG_CB(interface, type)  \
static void ecu_config_can_##interface##_##type##_cb(CAN_HANDLE_TYPE *hcan, uint32_t arg2)   \
{                                                         \
  can_ctx_t *can = ecu_comm_can_ctx[interface].ctx;            \
  if(can != NULL) {                                       \
    can_##type##_irq(can, arg2);                          \
  }                                                       \
}

#define ECU_CONFIG_CAN_IF_CB_DEFINE(interface)    \
    ECU_CONFIG_CAN_2ARG_CB(interface, rx_fifo0);  \
    ECU_CONFIG_CAN_2ARG_CB(interface, rx_fifo1);      \
    ECU_CONFIG_CAN_1ARG_CB(interface, rx_buffer);     \
    ECU_CONFIG_CAN_1ARG_CB(interface, error);         \

#define ECU_CONFIG_CAN_IF_CB_ASSIGN(can_ctx, interface)               \
    can_ctx->init.rx_fifo0_cb    = ecu_config_can_##interface##_rx_fifo0_cb;   \
    can_ctx->init.rx_fifo1_cb    = ecu_config_can_##interface##_rx_fifo1_cb;   \
    can_ctx->init.rx_buffer_cb   = ecu_config_can_##interface##_rx_buffer_cb;  \
    can_ctx->init.error_cb       = ecu_config_can_##interface##_error_cb;      \

ECU_CONFIG_CAN_IF_CB_DEFINE(ECU_COMM_CAN_1);

#else /* USE_HAL_FDCAN_REGISTER_CALLBACKS */

#define ECU_CONFIG_CAN_CB(hal_op, can_op)  \
INLINE void HAL_FDCAN_##hal_op##Callback(CAN_HANDLE_TYPE *hcan)   \
{                                                                 \
  can_t *can = NULL;                                              \
  error_t err;                                                    \
  for(int i = 0; i < ECU_COMM_CAN_MAX; i++) {                       \
    can = ecu_comm_can_ctx[i].ctx;                                     \
    if(err == E_OK) {                                             \
      if(can->cfg.hcan == hcan) {                                 \
        can_##can_op##_irq(can);                                  \
        break;                                                    \
      }                                                           \
    }                                                             \
  }                                                               \
}                                                                 \

ECU_CONFIG_CAN_CB(RxFifo0, rx_fifo0);
ECU_CONFIG_CAN_CB(RxFifo1, rx_fifo1);
ECU_CONFIG_CAN_CB(RxBufferNewMessage, rx_buffer);
ECU_CONFIG_CAN_CB(Error, error);

#endif /* USE_HAL_FDCAN_REGISTER_CALLBACKS */
#endif /* CORE_CM4 */

#ifdef CORE_CM4
error_t ecu_comm_can_init(ecu_comm_can_t instance, can_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX || ctx == NULL, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];
    can_ctx->ctx = ctx;

#if (USE_HAL_FDCAN_REGISTER_CALLBACKS == 1UL)
    switch(instance) {
      case ECU_COMM_CAN_1:
        ECU_CONFIG_CAN_IF_CB_ASSIGN(can_ctx, ECU_COMM_CAN_1);
        break;
      default:
        err = E_PARAM;
        break;
    }
#endif /* USE_HAL_CAN_REGISTER_CALLBACKS */

    err = can_init(can_ctx->ctx, &can_ctx->init);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_CAN, instance, false);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_CAN_CONFIGURE, 2u,
        ecu_comm_can_rpc_executor_configure_unpack, ecu_comm_can_rpc_executor_configure_execute, NULL, can_ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_CAN_RESET, 1u,
        ecu_comm_can_rpc_executor_reset_unpack, ecu_comm_can_rpc_executor_reset_execute, NULL, can_ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_CAN_TRANSMIT, 2u,
        ecu_comm_can_rpc_executor_transmit_unpack, ecu_comm_can_rpc_executor_transmit_execute, NULL, can_ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_CAN_RECEIVE, 1u,
        ecu_comm_can_rpc_executor_receive_unpack, ecu_comm_can_rpc_executor_receive_execute, ecu_comm_can_rpc_executor_receive_pack, can_ctx);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
#endif /* CORE_CM4 */

#ifdef CORE_CM7
error_t ecu_comm_can_get_default_config(ecu_comm_can_t instance, can_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX || config == NULL, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];

    memcpy(config, can_ctx->config_default, sizeof(can_config_t));
    config->enabled = ecu_comm_can_enabled_default[instance];

  } while(0);

  return err;
}
#endif /* CORE_CM7 */

error_t ecu_comm_can_configure(ecu_comm_can_t instance, const can_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX || config == NULL, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];

#ifdef CORE_CM7
    err = ecu_comm_rpc_call(&can_ctx->rpc_configure, ECU_IPC_RPC_FUNC_CAN_CONFIGURE,
        instance, config, sizeof(*config), ALIGNOF(can_config_t));
#endif /* CORE_CM7 */

#ifdef CORE_CM4
    BREAK_IF_ACTION(can_ctx->ctx != NULL && can_ctx->ctx->sleep.active, err = E_NOTRDY);

    memset(can_ctx->rx_callbacks, 0, sizeof(can_ctx->rx_callbacks));
    memset(can_ctx->err_callbacks, 0, sizeof(can_ctx->err_callbacks));
    can_ctx->rx_callbacks_count = 0;
    can_ctx->err_callbacks_count = 0;

    err = can_configure(can_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_CAN, instance, can_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);
#endif /* CORE_CM4 */

  } while(0);

  return err;
}

error_t ecu_comm_can_reset(ecu_comm_can_t instance)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];

#ifdef CORE_CM7
    err = ecu_comm_rpc_call(&can_ctx->rpc_reset, ECU_IPC_RPC_FUNC_CAN_RESET,
        instance, NULL, 0u, 1u);
#endif /* CORE_CM7 */

#ifdef CORE_CM4
    err = can_reset(can_ctx->ctx);
#endif /* CORE_CM4 */

  } while(0);

  return err;
}

error_t ecu_comm_can_transmit(ecu_comm_can_t instance, const can_message_t *message)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];

#ifdef CORE_CM7
    BREAK_IF_ACTION(message == NULL, err = E_PARAM);
    err = ecu_comm_rpc_call(&can_ctx->rpc_transmit, ECU_IPC_RPC_FUNC_CAN_TRANSMIT,
        instance, message, sizeof(*message), ALIGNOF(can_message_t));
#endif /* CORE_CM7 */

#ifdef CORE_CM4
    err = can_tx(can_ctx->ctx, message);
#endif /* CORE_CM4 */

  } while(0);

  return err;
}

error_t ecu_comm_can_receive(ecu_comm_can_t instance, can_message_t *message)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX || message == NULL, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];

#ifdef CORE_CM7
    err = ecu_comm_rpc_read(&can_ctx->rpc_receive, ECU_IPC_RPC_FUNC_CAN_RECEIVE,
        instance, message, sizeof(can_message_t), ALIGNOF(can_message_t), NULL);
#endif /* CORE_CM7 */

#ifdef CORE_CM4
    err = can_rx(can_ctx->ctx, message);
#endif /* CORE_CM4 */

  } while(0);

  return err;
}

#ifdef CORE_CM4
error_t ecu_comm_can_sleep_prepare(void)
{
  error_t err = E_OK;
  can_ctx_t *ctx;

  for(ecu_comm_can_t i = 0; i < ECU_COMM_CAN_MAX; i++) {
    ctx = ecu_comm_can_ctx[i].ctx;
    if(ctx != NULL && ctx->configured) {
      err = can_sleep_prepare(ctx);
      if(err != E_OK) {
        (void)ecu_comm_can_sleep_resume();
        break;
      }
    }
  }

  return err;
}

error_t ecu_comm_can_sleep_resume(void)
{
  error_t err = E_OK;
  error_t result;
  can_ctx_t *ctx;

  for(ecu_comm_can_t i = 0; i < ECU_COMM_CAN_MAX; i++) {
    ctx = ecu_comm_can_ctx[i].ctx;
    if(ctx != NULL) {
      result = can_sleep_resume(ctx);
      if(err == E_OK) {
        err = result;
      }
    }
  }

  return err;
}

bool ecu_comm_can_sleep_wakeup_pending(void)
{
  for(ecu_comm_can_t i = 0; i < ECU_COMM_CAN_MAX; i++) {
    if(can_sleep_wakeup_pending(ecu_comm_can_ctx[i].ctx)) {
      return true;
    }
  }

  return false;
}

error_t ecu_comm_can_register_rx_callback(ecu_comm_can_t instance, uint32_t msg_id_start, uint32_t msg_id_end, ecu_comm_can_rx_callback_t func, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;
  ecu_comm_can_callback_usrdata_t *cb;
  uint32_t cb_count;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];
    cb_count = can_ctx->rx_callbacks_count;

    BREAK_IF_ACTION(cb_count >= CAN_RX_CB_MAX, err = E_OVERFLOW);

    cb = &can_ctx->rx_callbacks[cb_count];
    cb->msg_id_start = msg_id_start;
    cb->msg_id_end = msg_id_end;
    cb->instance = instance;
    cb->ctx = can_ctx;
    cb->func = func;
    cb->usrdata = usrdata;

    err = can_register_rx_callback(can_ctx->ctx, msg_id_start, msg_id_end, ecu_comm_can_rx_callback, cb);
    if(err == E_OK) {
      can_ctx->rx_callbacks_count = ++cb_count;
    }

  } while(0);

  return err;
}

error_t ecu_comm_can_register_err_callback(ecu_comm_can_t instance, ecu_comm_can_err_callback_t func, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx;
  ecu_comm_can_callback_usrdata_t *cb;
  uint32_t cb_count;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_CAN_MAX, err = E_PARAM);

    can_ctx = &ecu_comm_can_ctx[instance];
    cb_count = can_ctx->err_callbacks_count;

    BREAK_IF_ACTION(cb_count >= CAN_ERR_CB_MAX, err = E_OVERFLOW);

    cb = &can_ctx->err_callbacks[cb_count];
    cb->instance = instance;
    cb->ctx = can_ctx;
    cb->func = func;
    cb->usrdata = usrdata;


    err = can_register_err_callback(can_ctx->ctx, ecu_comm_can_err_callback, cb);
    if(err == E_OK) {
      can_ctx->err_callbacks_count = ++cb_count;
    }

  } while(0);

  return err;
}

static void ecu_comm_can_rx_callback(can_ctx_t *ctx, const can_message_t *message, void *usrdata)
{
  ecu_comm_can_callback_usrdata_t *cb = (ecu_comm_can_callback_usrdata_t *)usrdata;
  ecu_comm_can_ctx_t *can_ctx;
  ecu_comm_can_rx_callback_t func;

  do {
    BREAK_IF(cb == NULL);
    can_ctx = cb->ctx;
    BREAK_IF(can_ctx == NULL);
    BREAK_IF(can_ctx->ctx != ctx);
    if(cb->func != NULL) {
      func = (ecu_comm_can_rx_callback_t)cb->func;
      func(cb->instance, message, cb->usrdata);
    }
  } while(0);
}

static void ecu_comm_can_err_callback(can_ctx_t *ctx, void *usrdata)
{
  ecu_comm_can_callback_usrdata_t *cb = (ecu_comm_can_callback_usrdata_t *)usrdata;
  ecu_comm_can_ctx_t *can_ctx;
  ecu_comm_can_err_callback_t func;

  do {
    BREAK_IF(cb == NULL);
    can_ctx = cb->ctx;
    BREAK_IF(can_ctx == NULL);
    BREAK_IF(can_ctx->ctx != ctx);
    if(cb->func != NULL) {
      func = (ecu_comm_can_err_callback_t)cb->func;
      func(cb->instance, cb->usrdata);
    }
  } while(0);
}

static error_t ecu_comm_can_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &can_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      case 1:
        err = ipc_rpc_unpack_ptr(buffer, capacity,
            &can_ctx->rpc_pointer, sizeof(can_config_t),
            p_pos, ALIGNOF(can_config_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    err = ecu_comm_can_configure(can_ctx->rpc_instance, can_ctx->rpc_pointer);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &can_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    err = ecu_comm_can_reset(can_ctx->rpc_instance);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_transmit_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &can_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      case 1:
        err = ipc_rpc_unpack_ptr(buffer, capacity,
            &can_ctx->rpc_pointer, sizeof(can_message_t),
            p_pos, ALIGNOF(can_message_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_transmit_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    err = ecu_comm_can_transmit(can_ctx->rpc_instance, can_ctx->rpc_pointer);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_receive_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &can_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_receive_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);

    *p_result = ecu_comm_can_receive(can_ctx->rpc_instance, &can_ctx->rpc_message);
    if(*p_result == E_OK) {
      *p_resp_count = 1u;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_can_rpc_executor_receive_pack(uint32_t arg_index, void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_can_ctx_t *can_ctx = usrdata;

  do {
    BREAK_IF_ACTION(can_ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(arg_index != 0u, err = E_PARAM);

    err = ipc_rpc_pack(buffer, capacity, &can_ctx->rpc_message, sizeof(can_message_t),
        p_pos, ALIGNOF(can_message_t));

  } while(0);

  return err;
}

#endif /* CORE_CM4 */
