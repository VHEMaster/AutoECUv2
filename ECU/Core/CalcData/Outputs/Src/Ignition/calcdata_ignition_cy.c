/*
 * calcdata_ignition_cy.c
 *
 *  Created on: Dec 24, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_cy.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_CYLINDER_INPUT_IGNITION_BASE_ADVANCE_ADDITIVE = 0,
  CALCDATA_IGNITION_CYLINDER_INPUT_KNOCK_RETARD
}ecu_core_calcdata_ignition_cylinder_input_t;

typedef enum {
  CALCDATA_IGNITION_CYLINDER_OUTPUT_IGNITION_ADVANCE_ADDITIVE = 0
}ecu_core_calcdata_ignition_cylinder_output_t;

static void ignition_cylinder(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_CYLINDER_INPUT_IGNITION_BASE_ADVANCE_ADDITIVE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_CYLINDER,
            .cylinder = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
                .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_IGNITION_BASE_ADVANCE_ADDITIVE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_CYLINDER_INPUT_KNOCK_RETARD] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_CYLINDER,
            .cylinder = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
                .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_KNOCK_RETARD
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_CYLINDER_OUTPUT_IGNITION_ADVANCE_ADDITIVE] = {
        .address = CALCDATA_ADDRESS_CYLINDER,
        .cylinder = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
            .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_IGNITION_ADVANCE_ADDITIVE
        }
    }
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_CYLINDER,
    .process = ignition_cylinder,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_CY,
    .steps = &step_config,
    .steps_count = 1
};

static void ignition_cylinder(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[CALCDATA_IGNITION_CYLINDER_INPUT_IGNITION_BASE_ADVANCE_ADDITIVE].value;
  const ecu_core_runtime_value_ctx_t *knock = step->inputs[CALCDATA_IGNITION_CYLINDER_INPUT_KNOCK_RETARD].value;

  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_CYLINDER_OUTPUT_IGNITION_ADVANCE_ADDITIVE, (ecu_core_runtime_value_ctx_t) {
      .value = ecu_get_value_safe(advance, 0.0f) - MAX(0.0f, ecu_get_value_safe(knock, 0.0f)),
      .valid = true
  });
}

error_t calcdata_ignition_cy_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
