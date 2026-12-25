/*
 * calcdata_injection_cy.c
 *
 *  Created on: Dec 24, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_cy.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_CYLINDER_INPUT_FUEL_TRIM = 0,
  CALCDATA_INJECTION_CYLINDER_INPUT_LAMBDA_TRIM
}ecu_core_calcdata_injection_cylinder_input_t;

typedef enum {
  CALCDATA_INJECTION_CYLINDER_OUTPUT_FUEL_FACTOR = 0
}ecu_core_calcdata_injection_cylinder_output_t;

static void injection_cylinder(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_CYLINDER_INPUT_FUEL_TRIM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_CYLINDER,
            .cylinder = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
                .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_FUEL_TRIM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_CYLINDER_INPUT_LAMBDA_TRIM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_CYLINDER,
            .cylinder = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
                .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_LAMBDA_TRIM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_CYLINDER_OUTPUT_FUEL_FACTOR] = {
        .address = CALCDATA_ADDRESS_CYLINDER,
        .cylinder = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
            .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_FUEL_FACTOR
        }
    }
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_CYLINDER,
    .process = injection_cylinder,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_CY,
    .steps = &step_config,
    .steps_count = 1
};

static void injection_cylinder(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *fuel_trim = step->inputs[CALCDATA_INJECTION_CYLINDER_INPUT_FUEL_TRIM].value;
  const ecu_core_runtime_value_ctx_t *lambda_trim = step->inputs[CALCDATA_INJECTION_CYLINDER_INPUT_LAMBDA_TRIM].value;

  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_CYLINDER_OUTPUT_FUEL_FACTOR, (ecu_core_runtime_value_ctx_t) {
      .value = calcdata_injection_fuel_factor(fuel_trim, lambda_trim),
      .valid = true
  });
}

error_t calcdata_injection_cy_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
