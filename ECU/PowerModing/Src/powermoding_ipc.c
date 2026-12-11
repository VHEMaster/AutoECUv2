/*
 * powermoding_ipc.c
 *
 *  Created on: Dec 6, 2026
 */

#include "powermoding_ipc.h"
#include "powermoding.h"
#include "config_ipc.h"
#include "ipc_rpc_pack.h"
#ifdef CORE_CM7
#include "config_ipc_rpc_executor.h"
#endif /* CORE_CM7 */
#ifdef CORE_CM4
#include "ipc_rpc_caller_fsm.h"
#endif /* CORE_CM4 */

#ifdef CORE_CM7
static error_t powermoding_rpc_unpack(uint32_t arg_index, const void *buffer,
    uint32_t bytes, uint32_t *pos, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  switch(arg_index) {
    case 0:
      return ipc_rpc_unpack(buffer, bytes, &ctx->user, sizeof(ctx->user), pos, ALIGNOF(uint32_t));
    case 1:
      return ipc_rpc_unpack(buffer, bytes, &ctx->request, sizeof(ctx->request), pos, ALIGNOF(uint32_t));
    default:
      return E_PARAM;
  }
}

static error_t powermoding_rpc_pack(uint32_t arg_index, void *buffer,
    uint32_t capacity, uint32_t *pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  do {
    BREAK_IF_ACTION(arg_index != 0u, err = E_PARAM);

    err = ipc_rpc_pack(buffer, capacity, &ctx->response, sizeof(ctx->response), pos, ALIGNOF(uint32_t));

  } while(0);

  return err;
}

static error_t powermoding_rpc_get_user_request(uint32_t *resp_count, error_t *result, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;
  ecu_powermoding_request_t request;

  do {
    BREAK_IF_ACTION(ctx->user >= POWERMODING_USER_MAX, err = E_PARAM);

    *result = powermoding_get_user_request((ecu_powermoding_user_t)ctx->user, &request);
    BREAK_IF(*result != E_OK);

    ctx->response = request;
    *resp_count = 1u;

  } while(0);

  return err;
}

static error_t powermoding_rpc_user_request(uint32_t *resp_count, error_t *result, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  do {
    *resp_count = 0u;
    BREAK_IF_ACTION(ctx->user >= POWERMODING_USER_MAX || ctx->request >= POWERMODING_REQ_MAX, err = E_PARAM);

    *result = powermoding_user_request((ecu_powermoding_user_t)ctx->user, (ecu_powermoding_request_t)ctx->request);

  } while(0);

  return err;
}

static error_t powermoding_rpc_user_reset(uint32_t *resp_count, error_t *result, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  do {
    *resp_count = 0u;
    BREAK_IF_ACTION(ctx->user >= POWERMODING_USER_MAX, err = E_PARAM);

    *result = powermoding_user_reset((ecu_powermoding_user_t)ctx->user);

  } while(0);

  return err;
}

static error_t powermoding_rpc_mode_get(uint32_t *resp_count, error_t *result, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;
  ecu_powermoding_mode_t mode;

  *result = powermoding_mode_get(&mode);
  if(*result == E_OK) {
    ctx->response = mode;
    *resp_count = 1u;
  }

  return E_OK;
}

static error_t powermoding_rpc_ecu_shutdown_acquired(uint32_t *resp_count, error_t *result, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;
  bool value;

  *result = powermoding_ecu_shutdown_acquired(&value);
  if(*result == E_OK) {
    ctx->response = value;
    *resp_count = 1u;
  }

  return E_OK;
}

static error_t powermoding_rpc_power_shutdown_acquired(uint32_t *resp_count, error_t *result, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;
  bool value;

  *result = powermoding_power_shutdown_acquired(&value);
  if(*result == E_OK) {
    ctx->response = value;
    *resp_count = 1u;
  }

  return E_OK;
}

#endif /* CORE_CM7 */

#ifdef CORE_CM4
static error_t powermoding_rpc_start(uint32_t *func_id, uint32_t *args_count, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  *func_id = ctx->func;
  switch(ctx->func) {
    case ECU_IPC_RPC_FUNC_POWERMODING_MODE_GET:
    case ECU_IPC_RPC_FUNC_POWERMODING_ECU_SHUTDOWN_ACQUIRED:
    case ECU_IPC_RPC_FUNC_POWERMODING_POWER_SHUTDOWN_ACQUIRED:
      *args_count = 0u;
      break;
    case ECU_IPC_RPC_FUNC_POWERMODING_USER_REQUEST:
      *args_count = 2u;
      break;
    default:
      *args_count = 1u;
      break;
  }

  return E_OK;
}

static error_t powermoding_rpc_pack(uint32_t arg_index, void *buffer,
    uint32_t capacity, uint32_t *pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  do {
    BREAK_IF_ACTION(arg_index >= ITEMSOF(ctx->args), err = E_PARAM);

    err = ipc_rpc_pack(buffer, capacity, &ctx->args[arg_index], sizeof(ctx->args[0]), pos, ALIGNOF(uint32_t));

  } while(0);

  return err;
}

static error_t powermoding_rpc_unpack(uint32_t arg_index, error_t result,
    const void *buffer, uint32_t bytes, uint32_t *pos, void *usrdata)
{
  error_t err = E_OK;
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  do {
    BREAK_IF_ACTION(result != E_OK || ctx->output == NULL || ctx->fsm.resp_count != 1u ||
        arg_index != 0u || bytes != sizeof(ctx->response), err = E_BADRESP);

    err = ipc_rpc_unpack(buffer, bytes, &ctx->response, sizeof(ctx->response), pos, ALIGNOF(uint32_t));

  } while(0);

  return err;
}

static void powermoding_rpc_finish(error_t result, void *usrdata)
{
  ecu_powermoding_ipc_ctx_t *ctx = usrdata;

  if(result == E_OK && ctx->fsm.arg_index != (ctx->output != NULL ? 1u : 0u)) {
    ctx->fsm.result = E_BADRESP;
  }
}

error_t powermoding_ipc_call(ecu_powermoding_ipc_ctx_t *ctx, uint32_t func,
    uint32_t user, uint32_t request, const void *output, uint32_t *response)
{
  error_t err = E_OK;
  bool locked = false;

  do {
    BREAK_IF_ACTION(ctx->caller == NULL, err = E_NOTRDY);

    locked = ATOMIC_TRY_LOCK(ctx->locked);
    BREAK_IF_ACTION(!locked, err = E_BUSY);

    if(ctx->fsm.state == IPC_RPC_CALLER_FSM_IDLE) {
      ctx->func = func;
      ctx->args[0] = user;
      ctx->args[1] = request;
      ctx->output = output;
    } else {
      BREAK_IF_ACTION(ctx->func != func || ctx->args[0] != user || ctx->args[1] != request ||
          ctx->output != output, err = E_BUSY);
    }

    err = ipc_rpc_caller_fsm(ctx->caller, &ctx->fsm, powermoding_rpc_start, powermoding_rpc_pack,
        powermoding_rpc_unpack, powermoding_rpc_finish, ctx);
    BREAK_IF(err != E_OK || response == NULL);

    *response = ctx->response;

  } while(0);

  if(locked) {
    ATOMIC_RELEASE(ctx->locked);
  }

  return err;
}

#endif /* CORE_CM4 */

error_t powermoding_ipc_init(ecu_powermoding_ipc_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
#ifdef CORE_CM7
    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_GET_USER_REQUEST, 1u,
        powermoding_rpc_unpack, powermoding_rpc_get_user_request, powermoding_rpc_pack, ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_USER_REQUEST, 2u,
        powermoding_rpc_unpack, powermoding_rpc_user_request, NULL, ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_USER_RESET, 1u,
        powermoding_rpc_unpack, powermoding_rpc_user_reset, NULL, ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_MODE_GET, 0u,
        powermoding_rpc_unpack, powermoding_rpc_mode_get, powermoding_rpc_pack, ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_ECU_SHUTDOWN_ACQUIRED, 0u,
        powermoding_rpc_unpack, powermoding_rpc_ecu_shutdown_acquired, powermoding_rpc_pack, ctx);
    BREAK_IF(err != E_OK);

    err = ecu_ipc_rpc_executor_register_func(ECU_IPC_RPC_EXECUTOR_1, ECU_IPC_RPC_FUNC_POWERMODING_POWER_SHUTDOWN_ACQUIRED, 0u,
        powermoding_rpc_unpack, powermoding_rpc_power_shutdown_acquired, powermoding_rpc_pack, ctx);
    BREAK_IF(err != E_OK);
#else /* CORE_CM4 */
    err = ecu_ipc_get_rpc_caller_ctx(ECU_IPC_RPC_CALLER_1, &ctx->caller);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(ctx->caller == NULL, err = E_NOTRDY);
#endif /* CORE_CM7 */

  } while(0);

  return err;
}
