/*
 * calcdata_stepper_total.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Stepper/calcdata_stepper_total.h"
#include "Stepper/calcdata_stepper.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "calcdata_idle_control.h"

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IDLE_TOTAL_INPUT_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IDLE_TOTAL_INPUT_MAF] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_MAF
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IDLE_TOTAL_OUTPUT_FEEDBACK] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_TOTAL
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = calcdata_idle_total,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_STEPPER_CHILD_TOTAL,
    .steps = &step_config,
    .steps_count = 1
};

error_t calcdata_stepper_total_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
