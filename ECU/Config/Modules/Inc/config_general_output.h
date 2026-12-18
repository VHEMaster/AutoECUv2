/*
 * config_general_output.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_MODULES_INC_CONFIG_GENERAL_OUTPUT_H_
#define CONFIG_MODULES_INC_CONFIG_GENERAL_OUTPUT_H_

#include "config_modules.h"

typedef enum {
  ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_ACTIVE = 0,
  ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_FEEDBACK = ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_ACTIVE + GENERAL_OUTPUT_CHANNELS_MAX,
  ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_MAX = ECU_MODULE_GENERAL_OUTPUT_READ_PARAM_FEEDBACK + GENERAL_OUTPUT_CHANNELS_MAX
}ecu_module_general_output_read_params_t;

typedef enum {
  ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_VALUE = 0,
  ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FORCE = ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_VALUE + GENERAL_OUTPUT_CHANNELS_MAX,
  ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FEEDBACK = ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FORCE + GENERAL_OUTPUT_CHANNELS_MAX,
  ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_MAX = ECU_MODULE_GENERAL_OUTPUT_WRITE_PARAM_FEEDBACK + GENERAL_OUTPUT_CHANNELS_MAX
}ecu_module_general_output_write_params_t;

error_t ecu_modules_general_output_init(ecu_module_general_output_t instance, general_output_ctx_t *ctx);
error_t ecu_modules_general_output_get_default_config(ecu_module_general_output_t instance, general_output_config_t *config);
error_t ecu_modules_general_output_configure(ecu_module_general_output_t instance, const general_output_config_t *config);
error_t ecu_modules_general_output_reset(ecu_module_general_output_t instance);

#endif /* CONFIG_MODULES_INC_CONFIG_GENERAL_OUTPUT_H_ */
