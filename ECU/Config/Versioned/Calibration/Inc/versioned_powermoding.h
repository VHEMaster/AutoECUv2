/*
 * versioned_powermoding.h
 *
 *  Created on: Aug 18, 2025
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_SOFTWARE_INC_VERSIONED_POWERMODING_H_
#define CONFIG_VERSIONED_SOFTWARE_INC_VERSIONED_POWERMODING_H_

#include "common.h"
#include "time.h"
#include "powermoding_types.h"

typedef enum {
  ECU_CONFIG_POWERMODING_VERSION_V1 = 0,
  ECU_CONFIG_POWERMODING_VERSION_MAX
}ecu_config_powermoding_versions_t;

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

typedef struct {
    time_delta_us_t shutdown_state_phy_accept_time;

    time_delta_us_t mode_to_mode_debounce[POWERMODING_MODE_MAX][POWERMODING_MODE_MAX];

    uint32_t align ALIGNED_CACHE;
}ecu_config_powermoding_v1_t ALIGNED_CACHE;

typedef ecu_config_powermoding_v1_t ecu_config_powermoding_t;

#endif /* CONFIG_VERSIONED_SOFTWARE_INC_VERSIONED_POWERMODING_H_ */
