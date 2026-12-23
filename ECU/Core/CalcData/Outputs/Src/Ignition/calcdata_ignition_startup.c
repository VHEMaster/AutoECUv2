/*
 * calcdata_ignition_startup.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_startup.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_STARTUP_INPUT_STARTUP_IGNITION_ADVANCE = 0,

  CALCDATA_IGNITION_STARTUP_INPUT_MAX
}ecu_core_calcdata_ignition_startup_input_t;

typedef enum {
  CALCDATA_IGNITION_STARTUP_OUTPUT_STARTUP = 0,

  CALCDATA_IGNITION_STARTUP_OUTPUT_MAX
}ecu_core_calcdata_ignition_startup_output_t;

static void spark_startup(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_STARTUP_INPUT_STARTUP_IGNITION_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_STARTUP_OUTPUT_STARTUP] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_STARTUP
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_startup,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_STARTUP,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_startup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_IGNITION_STARTUP_INPUT_STARTUP_IGNITION_ADVANCE].value;
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_STARTUP_OUTPUT_STARTUP, *startup);
}

error_t calcdata_ignition_startup_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
