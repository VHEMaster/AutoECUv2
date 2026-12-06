/*
 * powermoding_types.h
 *
 *  Created on: Aug 17, 2025
 *      Author: VHEMaster
 */

#ifndef POWERMODING_INC_POWERMODING_TYPES_H_
#define POWERMODING_INC_POWERMODING_TYPES_H_

#include "common.h"
#include "config_modules_types.h"
#include "config_devices_types.h"
#include "config_comm_types.h"
#include "time.h"
#ifdef CORE_CM7
#include "versioned_powermoding.h"
#endif /* CORE_CM7 */
#ifdef CORE_CM4
#include "ipc_rpc_fsm_types.h"
#endif /* CORE_CM4 */

typedef enum {
  POWERMODING_USER_RSVD = 0,

  POWERMODING_USER_SIGNALS,
  POWERMODING_USER_IGNPOWER,

  POWERMODING_USER_QSPI,
  POWERMODING_USER_FLASH,
  POWERMODING_USER_TIMINGS,
  POWERMODING_USER_TURBOTIMER,

  POWERMODING_USER_UDSx,
  POWERMODING_USER_UDSx_LAST = POWERMODING_USER_UDSx + ECU_COMM_UDS_MAX - 1,

  POWERMODING_USER_ETCx,
  POWERMODING_USER_ETCx_LAST = POWERMODING_USER_ETCx + ECU_MODULE_ETC_MAX - 1,

  POWERMODING_USER_STEPPERx,
  POWERMODING_USER_STEPPERx_LAST = POWERMODING_USER_STEPPERx + ECU_DEVICE_STEPPER_MAX - 1,

  POWERMODING_USER_COOLINGFANx,
  POWERMODING_USER_COOLINGFANx_LAST = POWERMODING_USER_COOLINGFANx + ECU_MODULE_COOLINGFAN_MAX - 1,

  POWERMODING_USER_MAX
}ecu_powermoding_user_t;

typedef enum {
  POWERMODING_MODE_UNKNOWN = 0,
  POWERMODING_MODE_SHUTDOWN,
  POWERMODING_MODE_AWAKE,
  POWERMODING_MODE_IGN_INHIBITED,
  POWERMODING_MODE_IGN_RUNDOWN,
  POWERMODING_MODE_IGN_TURBOTIMER,
  POWERMODING_MODE_IGNITION,
  POWERMODING_MODE_CRANKING,
  POWERMODING_MODE_RUNNING,
  POWERMODING_MODE_MAX
}ecu_powermoding_mode_t;

typedef enum {
  POWERMODING_REQ_SHUTDOWN = 0,
  POWERMODING_REQ_AWAKE,
  POWERMODING_REQ_IGN_INHIBITED,
  POWERMODING_REQ_IGN_TURBOTIMER,
  POWERMODING_REQ_IGNITION,
  POWERMODING_REQ_RUNNING,
  POWERMODING_REQ_MAX
}ecu_powermoding_request_t;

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
    ecu_powermoding_ipc_ctx_t ipc;

#ifdef CORE_CM7
    const ecu_config_powermoding_t *config;
    time_us_t mode_switch_timestamp;
    ecu_powermoding_mode_t mode_current;
    ecu_powermoding_request_t requested;
    ecu_powermoding_request_t requests_user[POWERMODING_USER_MAX];

    time_delta_us_t turbotimer_requested_time;
    time_delta_us_t turbotimer_passed_time;
    ecu_powermoding_state_flag_t state_flags;

    bool configured;
#endif /* CORE_CM7 */
}ecu_powermoding_ctx_t;

#endif /* POWERMODING_INC_POWERMODING_TYPES_H_ */
