/*
 * powermoding_types.h
 *
 *  Created on: Aug 17, 2025
 *      Author: VHEMaster
 */

#ifndef POWERMODING_INC_POWERMODING_TYPES_H_
#define POWERMODING_INC_POWERMODING_TYPES_H_

#include "compiler.h"
#include "common.h"
#include "config_comm_types.h"
#include "time.h"
#include "versioned_powermoding.h"
#ifdef CORE_CM4
#include "ipc_rpc_fsm_types.h"
#endif /* CORE_CM4 */

typedef enum {
  POWERMODING_MODE_MASK_NONE = 0,
  POWERMODING_MODE_MASK_SHUTDOWN = (1u << POWERMODING_MODE_SHUTDOWN),
  POWERMODING_MODE_MASK_AWAKE = (1u << POWERMODING_MODE_AWAKE),
  POWERMODING_MODE_MASK_IGN_INHIBITED = (1u << POWERMODING_MODE_IGN_INHIBITED),
  POWERMODING_MODE_MASK_IGN_RUNDOWN = (1u << POWERMODING_MODE_IGN_RUNDOWN),
  POWERMODING_MODE_MASK_IGN_TURBOTIMER = (1u << POWERMODING_MODE_IGN_TURBOTIMER),
  POWERMODING_MODE_MASK_IGNITION = (1u << POWERMODING_MODE_IGNITION),
  POWERMODING_MODE_MASK_CRANKING = (1u << POWERMODING_MODE_CRANKING),
  POWERMODING_MODE_MASK_RUNNING = (1u << POWERMODING_MODE_RUNNING),
  POWERMODING_MODE_MASK_ALL = ((1u << POWERMODING_MODE_MAX) - 1u) & ~(1u << POWERMODING_MODE_UNKNOWN),
}ecu_powermoding_mode_mask_t;

typedef enum {
  POWERMODING_STATE_FLAG_NONE     = (1 << 0),
  POWERMODING_STATE_FLAG_CRANKING = (1 << 4),
  POWERMODING_STATE_FLAG_RUNNING  = (1 << 8),

  POWERMODING_STATE_FLAG_ALL =
      POWERMODING_STATE_FLAG_CRANKING |
      POWERMODING_STATE_FLAG_RUNNING,
}ecu_powermoding_state_flag_t;

typedef error_t (*ecu_powermoding_request_func_t)(ecu_powermoding_request_t request);
typedef error_t (*ecu_powermoding_reset_func_t)(void);
typedef error_t (*ecu_powermoding_mode_get_func_t)(ecu_powermoding_mode_t *p_mode);

typedef struct {
    ecu_powermoding_request_func_t request;
    ecu_powermoding_reset_func_t reset;
    ecu_powermoding_mode_get_func_t mode_get;
}ecu_powermoding_cb_funcs_t;

typedef struct {
#ifdef CORE_CM7
    uint32_t user;
    uint32_t request;
#endif /* CORE_CM7 */
#ifdef CORE_CM4
    ATOMIC_LOCK_TYPE locked;
    ipc_rpc_caller_fsm_ctx_t fsm;
    ipc_rpc_caller_ctx_t *caller;
    uint32_t func;
    uint32_t args[2];
    const void *output;
#endif /* CORE_CM4 */
    uint32_t response;
}ecu_powermoding_ipc_ctx_t;

typedef struct {
    bool ecu_acquired;
    bool power_acquired;
}ecu_powermoding_shutdown_ctx_t;

typedef struct {
    ecu_powermoding_ipc_ctx_t ipc;

#ifdef CORE_CM7
    const ecu_config_powermoding_t *config;
    time_us_t mode_switch_timestamp;
    time_us_t mode_debounce_timestamp;
    ecu_powermoding_mode_t mode_current;
    ecu_powermoding_mode_t mode_request;
    ecu_powermoding_mode_t mode_debounce_request;
    ecu_powermoding_request_t requested;
    ecu_powermoding_request_t requests_user[POWERMODING_USER_MAX];
    bool request_updated;

    ecu_powermoding_state_flag_t state_flags;
    ecu_powermoding_shutdown_ctx_t shutdown;

    bool configured;
#endif /* CORE_CM7 */
}ecu_powermoding_ctx_t;

STATIC_INLINE bool powermoding_mode_mask_check(ecu_powermoding_mode_mask_t mask, ecu_powermoding_mode_t mode)
{
  return mode > POWERMODING_MODE_UNKNOWN && mode < POWERMODING_MODE_MAX && (mask & (1u << mode)) != 0u;
}

#endif /* POWERMODING_INC_POWERMODING_TYPES_H_ */
