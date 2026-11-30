/*
 * config_uds.c
 *
 *  Created on: Oct 23, 2025
 *      Author: vhemaster
 */

#include <string.h>
#include "config_uds.h"
#if defined(CORE_CM7) && !defined(BOOTLOADER)
#include "config_comm_rpc.h"
#endif /* CORE_CM7 && !BOOTLOADER */
#ifdef CORE_CM4
#include "config_ipc_rpc_executor.h"
#include "ipc_rpc_pack.h"
#endif /* CORE_CM4 */
#include "compiler.h"

typedef struct ecu_comm_uds_ctx_tag ecu_comm_uds_ctx_t;

#if defined(CORE_CM4) || defined(BOOTLOADER)
static void ecu_comm_uds_error_callback(uds_ctx_t *ctx, uds_error_code_t code, void *userdata);

#ifndef BOOTLOADER
static error_t ecu_comm_uds_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_uds_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
static error_t ecu_comm_uds_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata);
static error_t ecu_comm_uds_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata);
#endif /* BOOTLOADER */
#endif /* CORE_CM4 || BOOTLOADER */

typedef struct ecu_comm_uds_ctx_tag {
#ifdef CORE_CM7
#ifndef BOOTLOADER
    ecu_comm_rpc_ctx_t rpc_configure;
    ecu_comm_rpc_ctx_t rpc_reset;
#endif /* BOOTLOADER */
    const uds_config_t *config_default;
#endif /* CORE_CM7 */
#if defined(CORE_CM4) || defined(BOOTLOADER)
    uds_init_ctx_t init;
    uds_ctx_t *ctx;

#ifndef BOOTLOADER
    ecu_comm_instance_t rpc_instance;
    const void *rpc_pointer;
#endif /* BOOTLOADER */
#endif /* CORE_CM4 || BOOTLOADER */
}ecu_comm_uds_ctx_t;

#ifdef CORE_CM7
static const uds_config_t ecu_comm_uds_config_default = {

};

static const bool ecu_comm_uds_enabled_default[ECU_COMM_UDS_MAX] = {
    [ECU_COMM_UDS_1] = true,
    [ECU_COMM_UDS_2] = true,
    [ECU_COMM_UDS_3] = true
};
#endif /* CORE_CM7 */

static RAM_SECTION ecu_comm_uds_ctx_t ecu_comm_uds_ctx[ECU_COMM_UDS_MAX] = {
    [ECU_COMM_UDS_1] = {
#if defined(CORE_CM4) || defined(BOOTLOADER)
      .init = {
          .error_callback = ecu_comm_uds_error_callback,
          .callback_userdata = NULL,
      },
#endif /* CORE_CM4 || BOOTLOADER */
#ifdef CORE_CM7
      .config_default = &ecu_comm_uds_config_default,
#endif /* CORE_CM7 */
    },
    [ECU_COMM_UDS_2] = {
#if defined(CORE_CM4) || defined(BOOTLOADER)
      .init = {
          .error_callback = ecu_comm_uds_error_callback,
          .callback_userdata = NULL,
      },
#endif /* CORE_CM4 || BOOTLOADER */
#ifdef CORE_CM7
      .config_default = &ecu_comm_uds_config_default,
#endif /* CORE_CM7 */
    },
    [ECU_COMM_UDS_3] = {
#if defined(CORE_CM4) || defined(BOOTLOADER)
      .init = {
          .error_callback = ecu_comm_uds_error_callback,
          .callback_userdata = NULL,
      },
#endif /* CORE_CM4 || BOOTLOADER */
#ifdef CORE_CM7
      .config_default = &ecu_comm_uds_config_default,
#endif /* CORE_CM7 */
    },
};

#if defined(CORE_CM4) || defined(BOOTLOADER)
error_t ecu_comm_uds_init(ecu_comm_uds_t instance, uds_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_UDS_MAX || ctx == NULL, err = E_PARAM);

    uds_ctx = &ecu_comm_uds_ctx[instance];
    uds_ctx->ctx = ctx;

    uds_ctx->init.callback_userdata = (void *)uds_ctx;

    err = uds_init(uds_ctx->ctx, &uds_ctx->init);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_UDS, instance, false);
    BREAK_IF(err != E_OK);

#ifndef BOOTLOADER
    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_UDS_CONFIGURE, 2u,
        ecu_comm_uds_rpc_executor_configure_unpack, ecu_comm_uds_rpc_executor_configure_execute, NULL, uds_ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_UDS_RESET, 1u,
        ecu_comm_uds_rpc_executor_reset_unpack, ecu_comm_uds_rpc_executor_reset_execute, NULL, uds_ctx);
    BREAK_IF(err != E_OK);
#endif /* BOOTLOADER */
  } while(0);

  return err;
}
#endif /* CORE_CM4 || BOOTLOADER */

#ifdef CORE_CM7
error_t ecu_comm_uds_get_default_config(ecu_comm_uds_t instance, uds_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_UDS_MAX || config == NULL, err = E_PARAM);

    uds_ctx = &ecu_comm_uds_ctx[instance];

    memcpy(config, uds_ctx->config_default, sizeof(uds_config_t));
    config->enabled = ecu_comm_uds_enabled_default[instance];

  } while(0);

  return err;
}
#endif /* CORE_CM7 */

error_t ecu_comm_uds_configure(ecu_comm_uds_t instance, const uds_config_t *config)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_UDS_MAX || config == NULL, err = E_PARAM);

    uds_ctx = &ecu_comm_uds_ctx[instance];

#if defined(CORE_CM7) && !defined(BOOTLOADER)
    err = ecu_comm_rpc_call(&uds_ctx->rpc_configure, ECU_IPC_RPC_FUNC_UDS_CONFIGURE,
        instance, config, sizeof(*config), ALIGNOF(uds_config_t));
#endif /* CORE_CM7 && !BOOTLOADER */

#if defined(CORE_CM4) || defined(BOOTLOADER)
    err = uds_configure(uds_ctx->ctx, config);
    BREAK_IF(err != E_OK);

    err = ecu_comm_set_comm_enabled(ECU_COMM_TYPE_UDS, instance, uds_ctx->ctx->config.enabled);
    BREAK_IF(err != E_OK);
#endif /* CORE_CM4 || BOOTLOADER */

  } while(0);

  return err;
}

error_t ecu_comm_uds_reset(ecu_comm_uds_t instance)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_COMM_UDS_MAX, err = E_PARAM);

    uds_ctx = &ecu_comm_uds_ctx[instance];

#if defined(CORE_CM7) && !defined(BOOTLOADER)
    err = ecu_comm_rpc_call(&uds_ctx->rpc_reset, ECU_IPC_RPC_FUNC_UDS_RESET,
        instance, NULL, 0u, 1u);
#endif /* CORE_CM7 && !BOOTLOADER */

#if defined(CORE_CM4) || defined(BOOTLOADER)
    err = uds_reset(uds_ctx->ctx);
#endif /* CORE_CM4 || BOOTLOADER */

  } while(0);

  return err;
}

#if defined(CORE_CM4) || defined(BOOTLOADER)
static void ecu_comm_uds_error_callback(uds_ctx_t *ctx, uds_error_code_t code, void *userdata)
{
  // TODO: IMPLEMENT
}
#endif /* CORE_CM4 || BOOTLOADER */

#ifdef CORE_CM4
static error_t ecu_comm_uds_rpc_executor_configure_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx = usrdata;

  do {
    BREAK_IF_ACTION(uds_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &uds_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      case 1:
        err = ipc_rpc_unpack_ptr(buffer, capacity,
            &uds_ctx->rpc_pointer, sizeof(uds_config_t),
            p_pos, ALIGNOF(uds_config_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_uds_rpc_executor_configure_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx = usrdata;

  do {
    BREAK_IF_ACTION(uds_ctx == NULL, err = E_PARAM);

    err = ecu_comm_uds_configure(uds_ctx->rpc_instance, uds_ctx->rpc_pointer);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_uds_rpc_executor_reset_unpack(uint32_t arg_index, const void *buffer, uint32_t capacity, uint32_t *p_pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx = usrdata;

  do {
    BREAK_IF_ACTION(uds_ctx == NULL, err = E_PARAM);

    switch(arg_index) {
      case 0:
        err = ipc_rpc_unpack(buffer, capacity,
            &uds_ctx->rpc_instance, sizeof(ecu_comm_instance_t),
            p_pos, ALIGNOF(ecu_comm_instance_t));
        break;
      default:
        err = E_PARAM;
        break;
    }

  } while(0);

  return err;
}

static error_t ecu_comm_uds_rpc_executor_reset_execute(uint32_t *p_resp_count, error_t *p_result, void *usrdata)
{
  error_t err = E_OK;
  ecu_comm_uds_ctx_t *uds_ctx = usrdata;

  do {
    BREAK_IF_ACTION(uds_ctx == NULL, err = E_PARAM);

    err = ecu_comm_uds_reset(uds_ctx->rpc_instance);
    if(err != E_AGAIN) {
      *p_result = err;
      err = E_OK;
    }

  } while(0);

  return err;
}
#endif /* CORE_CM4 */
