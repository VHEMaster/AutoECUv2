/*
 * powermoding.c
 *
 *  Created on: Aug 16, 2025
 *      Author: VHEMaster
 */

#include "powermoding.h"
#include "powermoding_ipc.h"
#include "common.h"
#ifdef CORE_CM7
#include "powermoding_fsm.h"
#include "powermoding_private.h"
#endif /* CORE_CM7 */
#ifdef CORE_CM4
#include "config_ipc_types.h"
#endif /* CORE_CM4 */

static ecu_powermoding_ctx_t powermoding_ctx = {0};

error_t powermoding_init(void)
{
  error_t err = E_OK;
#ifdef CORE_CM7
  time_us_t now;
#endif /* CORE_CM7 */
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    memset(ctx, 0, sizeof(ecu_powermoding_ctx_t));

#ifdef CORE_CM7
    now = time_now_us();
    ctx->mode_current = POWERMODING_MODE_UNKNOWN;
    ctx->mode_request = POWERMODING_MODE_UNKNOWN;
    ctx->mode_debounce_request = POWERMODING_MODE_UNKNOWN;
    ctx->mode_switch_timestamp = now;
    ctx->mode_debounce_timestamp = now;

    ctx->configured = false;
#endif /* CORE_CM7 */

    err = powermoding_ipc_init(&ctx->ipc);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}

#ifdef CORE_CM7
error_t powermoding_get_ctx(ecu_powermoding_ctx_t **p_ctx)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(p_ctx == NULL, err = E_PARAM);

    *p_ctx = ctx;

  } while(0);

  return err;
}

error_t powermoding_set_config(const ecu_config_powermoding_t *config)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(config->shutdown_strategy >= POWERMODING_SHUTDOWN_STRATEGY_MAX, err = E_PARAM);

    ctx->configured = false;

    ctx->config = config;

    ctx->configured = true;

  } while(0);

  return err;
}

void powermoding_loop_slow(void)
{
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF(ctx->configured != true);

    powermoding_fsm(ctx);

  } while(0);
}

INLINE void powermoding_set_state_flag(ecu_powermoding_state_flag_t mask)
{
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF(ctx->configured != true);
    ctx->state_flags |= mask;

  } while(0);
}

INLINE void powermoding_clear_state_flag(ecu_powermoding_state_flag_t mask)
{
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF(ctx->configured != true);
    ctx->state_flags &= ~mask;

  } while(0);
}
#endif /* CORE_CM7 */

error_t powermoding_get_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t *p_mode_request)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;
#ifdef CORE_CM4
  uint32_t response;
#endif /* CORE_CM4 */

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(p_mode_request == NULL, err = E_PARAM);

#ifdef CORE_CM7
    *p_mode_request = ATOMIC_LOAD(ctx->requests_user[user]);
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_GET_USER_REQUEST,
        user, 0u, p_mode_request, &response);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(response >= POWERMODING_REQ_MAX, err = E_BADRESP);

    *p_mode_request = (ecu_powermoding_request_t)response;
#endif /* CORE_CM7 */

  } while(0);

  return err;
}

error_t powermoding_user_request(ecu_powermoding_user_t user, ecu_powermoding_request_t mode_request)
{
#ifdef CORE_CM7
  bool changed;
#endif /* CORE_CM7 */
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);
    BREAK_IF_ACTION(mode_request >= POWERMODING_REQ_MAX, err = E_PARAM);

#ifdef CORE_CM7
    changed = mode_request != ATOMIC_LOAD(ctx->requests_user[user]);
    if(changed) {
      ATOMIC_STORE_RELAXED(ctx->requests_user[user], mode_request);
      ATOMIC_STORE(ctx->request_updated, true);
    } else {
      ATOMIC_STORE(ctx->requests_user[user], mode_request);
    }
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_USER_REQUEST, user, mode_request, NULL, NULL);
    BREAK_IF(err != E_OK);
#endif /* CORE_CM7 */

  } while(0);

  return err;
}

error_t powermoding_user_reset(ecu_powermoding_user_t user)
{
#ifdef CORE_CM7
  bool changed;
#endif /* CORE_CM7 */
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;

  do {
    BREAK_IF_ACTION(user <= POWERMODING_USER_RSVD, err = E_PARAM);
    BREAK_IF_ACTION(user >= POWERMODING_USER_MAX, err = E_PARAM);

#ifdef CORE_CM7
    changed = POWERMODING_REQ_SHUTDOWN != ATOMIC_LOAD(ctx->requests_user[user]);
    if(changed) {
      ATOMIC_STORE_RELAXED(ctx->requests_user[user], POWERMODING_REQ_SHUTDOWN);
      ATOMIC_STORE(ctx->request_updated, true);
    } else {
      ATOMIC_STORE(ctx->requests_user[user], POWERMODING_REQ_SHUTDOWN);
    }
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_USER_RESET, user, 0u, NULL, NULL);
    BREAK_IF(err != E_OK);
#endif /* CORE_CM7 */

  } while(0);

  return err;
}

error_t powermoding_mode_get(ecu_powermoding_mode_t *mode)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;
#ifdef CORE_CM4
  uint32_t response;
#endif /* CORE_CM4 */

  do {
    BREAK_IF_ACTION(mode == NULL, err = E_PARAM);

#ifdef CORE_CM7
    *mode = ctx->mode_current;
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_MODE_GET, 0u, 0u, mode, &response);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(response >= POWERMODING_MODE_MAX, err = E_BADRESP);

    *mode = (ecu_powermoding_mode_t)response;
#endif /* CORE_CM7 */

  } while(0);

  return err;
}

error_t powermoding_ecu_shutdown_acquired(bool *value)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;
#ifdef CORE_CM4
  uint32_t response;
#endif /* CORE_CM4 */

  do {
    BREAK_IF_ACTION(value == NULL, err = E_PARAM);

#ifdef CORE_CM7
    *value = ctx->shutdown.ecu_acquired;
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_ECU_SHUTDOWN_ACQUIRED, 0u, 0u, value, &response);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(response >= POWERMODING_MODE_MAX, err = E_BADRESP);

    *value = (bool)response;
#endif /* CORE_CM7 */

  } while(0);

  return err;
}

error_t powermoding_power_shutdown_acquired(bool *value)
{
  error_t err = E_OK;
  ecu_powermoding_ctx_t *ctx = &powermoding_ctx;
#ifdef CORE_CM4
  uint32_t response;
#endif /* CORE_CM4 */

  do {
    BREAK_IF_ACTION(value == NULL, err = E_PARAM);

#ifdef CORE_CM7
    *value = ctx->shutdown.power_acquired;
#else /* CORE_CM4 */
    err = powermoding_ipc_call(&ctx->ipc, ECU_IPC_RPC_FUNC_POWERMODING_POWER_SHUTDOWN_ACQUIRED, 0u, 0u, value, &response);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(response >= POWERMODING_MODE_MAX, err = E_BADRESP);

    *value = (bool)response;
#endif /* CORE_CM7 */

  } while(0);

  return err;
}
