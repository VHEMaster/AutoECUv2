/*
 * config_router.c
 *
 *  Created on: Oct 19, 2025
 *      Author: VHEMaster
 */

#include "config_router.h"
#if defined(CORE_CM7) && !defined(BOOTLOADER)
#include "config_comm_rpc.h"
#endif /* CORE_CM7 && !BOOTLOADER */
#ifdef CORE_CM4
#include "config_ipc_rpc_executor.h"
#include "ipc_rpc_pack.h"
#endif /* CORE_CM4 */
#include "config_extern.h"
#include "common.h"

typedef struct ecu_comm_router_ctx_tag ecu_comm_router_ctx_t;

#ifdef CORE_CM4
static error_t ecu_comm_router_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_router_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_router_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_router_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
#endif /* CORE_CM4 */

typedef struct ecu_comm_router_ctx_tag {
#ifdef CORE_CM7
#ifndef BOOTLOADER
    ecu_comm_rpc_ctx_t rpc_configure;
    ecu_comm_rpc_ctx_t rpc_reset;
#endif /* BOOTLOADER */
  const router_config_t *config_default;
#endif /* CORE_CM7 */
#if defined(CORE_CM4) || defined(BOOTLOADER)
  router_init_ctx_t init;
  router_ctx_t *ctx;

#ifndef BOOTLOADER
    ecu_comm_instance_t rpc_instance;
    const void *rpc_pointer;
#endif /* BOOTLOADER */
#endif /* CORE_CM4 || BOOTLOADER */
}ecu_comm_router_ctx_t;

#ifdef CORE_CM7
static const router_config_t ecu_comm_router_default_config[ECU_COMM_ROUTER_MAX] = {
  [ECU_COMM_ROUTER_1] = {
      .can = {
          .signals = {
              .upstream_list = {

              },
              .downstream_list = {
                  {
                      .enabled = false,
                      .format = CAN_FRAME_FORMAT_CLASSIC,
                      .msg_id_1_start = 0x100,
                      .msg_id_2_end = 0x1FF,
                      .can_instance = ECU_COMM_CAN_1,
                      .signals_instance = ECU_COMM_SIGNALS_1,
                  },
              },
          },
      },
      .diagnostics = {
          .can_isotp = {
              [ECU_COMM_ISOTP_1] = {
                  .enabled = true,
                  .format = CAN_FRAME_FORMAT_CLASSIC,
                  .can_instance = ECU_COMM_CAN_1,
                  .uds_instance = ECU_COMM_UDS_1,
#ifdef BOOTLOADER
                  .obd2_instance = ECU_COMM_NONE,
                  .upstream_phy_msg_id = 0x7E0,
                  .upstream_func_msg_id = 0x7E0,
#else
                  .obd2_instance = ECU_COMM_OBD2_1,
                  .upstream_phy_msg_id = 0x7E0,
                  .upstream_func_msg_id = 0x7DF,
#endif /* BOOTLOADER */
                  .downstream_msg_id = 0x7E8,
              },
              [ECU_COMM_ISOTP_2] = {
#ifdef BOOTLOADER
                  .enabled = true,
                  .format = CAN_FRAME_FORMAT_FDCAN,
                  .can_instance = ECU_COMM_CAN_1,
                  .uds_instance = ECU_COMM_UDS_2,
                  .obd2_instance = ECU_COMM_NONE,
                  .upstream_phy_msg_id = 0x7E0,
                  .upstream_func_msg_id = 0x7E0,
                  .downstream_msg_id = 0x7E8,
#endif /* BOOTLOADER */
              },
          },
          .doip = {
              [ECU_COMM_DOIP_1] = {
                  .enabled = true,
                  .uds_instance = ECU_COMM_UDS_3,
#ifdef BOOTLOADER
                  .obd2_instance = ECU_COMM_NONE,
#else
                  .obd2_instance = ECU_COMM_OBD2_3,
#endif /* BOOTLOADER */
              },
          },
          .kwp = {
              [ECU_COMM_KWP_1] = {
#ifndef BOOTLOADER
                  .enabled = true,
                  .uds_instance = ECU_COMM_UDS_2,
                  .obd2_instance = ECU_COMM_OBD2_2,
#endif /* BOOTLOADER */
              },
          },
      },
  },
};

static const bool ecu_comm_router_enabled_default[ECU_COMM_ROUTER_MAX] = {
    [ECU_COMM_ROUTER_1] = true,
};
#endif /* CORE_CM7 */

static RAM_SECTION ecu_comm_router_ctx_t ecu_comm_router_ctx[ECU_COMM_ROUTER_MAX] = {
    [ECU_COMM_ROUTER_1] = {
#if defined(CORE_CM4) || defined(BOOTLOADER)
      .init = {
          .signal_rx_callback = NULL,
          .error_callback = NULL,
          .callback_userdata = NULL,
      },
#endif /* CORE_CM4 || BOOTLOADER */
#ifdef CORE_CM7
      .config_default = &ecu_comm_router_default_config[ECU_COMM_ROUTER_1],
#endif /* CORE_CM7 */
    },
};

#if defined(CORE_CM4) || defined(BOOTLOADER)
error_t ecu_comm_router_init(ecu_comm_router_t instance, router_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_ROUTER_MAX || ctx == NULL, err = E_PARAM);

    router_ctx = &ecu_comm_router_ctx[instance];
    router_ctx->ctx = ctx;

    err = router_init(router_ctx->ctx, &router_ctx->init);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_ROUTER, instance, false);
    BREAK_IF(err != E_OK);

#ifndef BOOTLOADER
    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_ROUTER_CONFIGURE, 2u,
        ecu_comm_router_rpc_executor_configure_unpack, ecu_comm_router_rpc_executor_configure_execute, NULL, router_ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_ROUTER_RESET, 1u,
        ecu_comm_router_rpc_executor_reset_unpack, ecu_comm_router_rpc_executor_reset_execute, NULL, router_ctx);
    BREAK_IF(err != E_OK);
#endif /* BOOTLOADER */
  } while(0);

  return err;
}
#endif /* CORE_CM4 || BOOTLOADER */

#ifdef CORE_CM7
error_t ecu_comm_router_get_default_config(ecu_comm_router_t instance, router_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_ROUTER_MAX || config == NULL, err = E_PARAM);

    router_ctx = &ecu_comm_router_ctx[instance];

    memcpy(config, router_ctx->config_default, sizeof(router_config_t));
    config->enabled = ecu_comm_router_enabled_default[instance];

  } while(0);

  return err;
}
#endif /* CORE_CM7 */

error_t ecu_comm_router_configure(ecu_comm_router_t instance, const router_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_ROUTER_MAX || config == NULL, err = E_PARAM);

    router_ctx = &ecu_comm_router_ctx[instance];

#if defined(CORE_CM7) && !defined(BOOTLOADER)
    err = ecu_comm_rpc_call(&router_ctx->rpc_configure, ECU_IPC_RPC_FUNC_ROUTER_CONFIGURE,
        instance, config, sizeof(*config), ALIGNOF(router_config_t));
#endif /* CORE_CM7 && !BOOTLOADER */

#if defined(CORE_CM4) || defined(BOOTLOADER)
    err = router_configure(router_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_ROUTER, instance, router_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);
#endif /* CORE_CM4 || BOOTLOADER */

  } while(0);

  return err;
}

error_t ecu_comm_router_reset(ecu_comm_router_t instance)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_ROUTER_MAX, err = E_PARAM);

    router_ctx = &ecu_comm_router_ctx[instance];

#if defined(CORE_CM7) && !defined(BOOTLOADER)
    err = ecu_comm_rpc_call(&router_ctx->rpc_reset, ECU_IPC_RPC_FUNC_ROUTER_RESET,
        instance, NULL, 0u, 1u);
#endif /* CORE_CM7 && !BOOTLOADER */

#if defined(CORE_CM4) || defined(BOOTLOADER)
    err = router_reset(router_ctx->ctx);
#endif /* CORE_CM4 || BOOTLOADER */

  } while(0);

  return err;
}

#ifdef CORE_CM4
static error_t ecu_comm_router_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx = usrdata;

  do {
    BREAK_IF_ACTION(router_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &router_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      case 1:
        err = ipc_rpc_unpack_ptr(buffer, capacity,
            &router_ctx->rpc_pointer, sizeof(router_config_t),
            p_pos, ALIGNOF(router_config_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_router_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx = usrdata;

  do {
    BREAK_IF_ACTION(router_ctx == NULL, err = E_PARAM);

    err = ecu_comm_router_configure(router_ctx->rpc_instance, router_ctx->rpc_pointer);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_router_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx = usrdata;

  do {
    BREAK_IF_ACTION(router_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &router_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_router_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_router_ctx_t *router_ctx = usrdata;

  do {
    BREAK_IF_ACTION(router_ctx == NULL, err = E_PARAM);

    err = ecu_comm_router_reset(router_ctx->rpc_instance);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}
#endif /* CORE_CM4 */
