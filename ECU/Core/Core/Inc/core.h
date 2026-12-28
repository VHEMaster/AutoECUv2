/*
 * core.h
 *
 *  Created on: Apr 3, 2024
 *      Author: VHEMaster
 */

#ifndef CORE_INC_CORE_H_
#define CORE_INC_CORE_H_

#include "common.h"
#include "config_engine.h"

#include "core_runtime.h"
#include "core_comm_types.h"
#include "powermoding_types.h"

typedef enum {
  ECU_CORE_INIT_FSM_INITIAL = 0,
  ECU_CORE_INIT_FSM_INIT_FLASH,
  ECU_CORE_INIT_FSM_READ_FLASH,
  ECU_CORE_INIT_FSM_INIT_DEVICES,
  ECU_CORE_INIT_FSM_INIT_SENSORS,
  ECU_CORE_INIT_FSM_INIT_TIMINGS,
  ECU_CORE_INIT_FSM_INIT_MODULES,
  ECU_CORE_INIT_FSM_INIT_COMM,
  ECU_CORE_INIT_FSM_COMPLETED,

}ecu_core_init_fsm_t;

typedef struct {
    const ecu_config_global_engine_t *engine_config;
    const ecu_config_engine_calibration_t *calibration;
    ecu_config_engine_runtime_t *runtime_config;
    const ecu_config_cylinders_t *plan_topology;
    ecu_core_comm_ctx_t comm;

    bool initialized;
    bool core_init_request;
    error_t core_init_errcode;

    ecu_core_init_fsm_t fsm_core_init;

    ecu_core_runtime_ctx_t runtime;
    ecu_powermoding_ctx_t *powermoding;
}ecu_core_ctx_t;

void core_init(void);

void core_loop_main(void);
void core_loop_slow(void);
void core_loop_comm(void);
void core_loop_fast(void);

void core_get_topology(const ecu_config_cylinders_t **p_topology);
void core_get_instance(ecu_core_ctx_t **p_ctx);

#endif /* CORE_INC_CORE_H_ */
