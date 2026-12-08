/*
 * config_powermoding.c
 *
 *  Created on: Aug 18, 2025
 *      Author: VHEMaster
 */

#include "common.h"
#include "config_calibration.h"
#include "versioned_calibration.h"

static const ecu_config_powermoding_t ecu_calibration_powermoding_config_default = {
    .shutdown_strategy = POWERMODING_SHUTDOWN_RELAY,
    .shutdown_state_phy_accept_time = 200 * TIME_US_IN_MS,
    .sleep_poll_period = 20 * TIME_US_IN_MS,
    .wakeup_hold_time = 5 * TIME_US_IN_S,
    .mode_to_mode_debounce = {
        [POWERMODING_MODE_SHUTDOWN] = {
            [POWERMODING_MODE_AWAKE]            = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 50 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_AWAKE] = {
            [POWERMODING_MODE_SHUTDOWN]         = 1000 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 50 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_IGN_INHIBITED] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 200 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 100 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_IGN_RUNDOWN] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 200 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 50 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_IGN_TURBOTIMER] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 1000 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 200 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 50 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_IGNITION] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 1000 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 20 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 20 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_CRANKING] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 1000 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 20 * TIME_US_IN_MS,
            [POWERMODING_MODE_RUNNING]          = 20 * TIME_US_IN_MS,
        },
        [POWERMODING_MODE_RUNNING] = {
            [POWERMODING_MODE_SHUTDOWN]         = 0,
            [POWERMODING_MODE_AWAKE]            = 1000 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_INHIBITED]    = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_RUNDOWN]      = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGN_TURBOTIMER]   = 100 * TIME_US_IN_MS,
            [POWERMODING_MODE_IGNITION]         = 50 * TIME_US_IN_MS,
            [POWERMODING_MODE_CRANKING]         = 20 * TIME_US_IN_MS,
        },
    },
    .user_ignore = { false },
};

error_t ecu_calibration_powermoding_get_default_config(ecu_calibration_instance_t instance, ecu_config_powermoding_t *config)
{
  error_t err = E_OK;

  do {
    (void)instance;

    memcpy(config, &ecu_calibration_powermoding_config_default, sizeof(ecu_config_powermoding_t));

  } while(0);

  return err;
}
