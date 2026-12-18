/*
 * config_general_input.h
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_MODULES_INC_CONFIG_GENERAL_INPUT_H_
#define CONFIG_MODULES_INC_CONFIG_GENERAL_INPUT_H_

#include "config_modules.h"

typedef enum {
  ECU_MODULE_GENERAL_INPUT_READ_PARAM_VALUE = 0,
  ECU_MODULE_GENERAL_INPUT_READ_PARAM_MAX = ECU_MODULE_GENERAL_INPUT_READ_PARAM_VALUE + GENERAL_INPUT_CHANNELS_MAX
}ecu_module_general_input_read_params_t;

typedef enum {
  ECU_MODULE_GENERAL_INPUT_WRITE_PARAM_VALUE = 0,
  ECU_MODULE_GENERAL_INPUT_WRITE_PARAM_MAX = ECU_MODULE_GENERAL_INPUT_WRITE_PARAM_VALUE + GENERAL_INPUT_CHANNELS_MAX
}ecu_module_general_input_write_params_t;

error_t ecu_modules_general_input_init(ecu_module_general_input_t instance, general_input_ctx_t *ctx);
error_t ecu_modules_general_input_get_default_config(ecu_module_general_input_t instance, general_input_config_t *config);
error_t ecu_modules_general_input_configure(ecu_module_general_input_t instance, const general_input_config_t *config);
error_t ecu_modules_general_input_reset(ecu_module_general_input_t instance);

#endif /* CONFIG_MODULES_INC_CONFIG_GENERAL_INPUT_H_ */
