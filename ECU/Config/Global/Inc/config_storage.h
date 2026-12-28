#ifndef CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_
#define CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_

#include "config_global.h"

void ecu_storage_register(const ecu_config_generic_config_t *config, uint32_t count);
void ecu_storage_changed(const void *data, uint32_t bytes);
error_t ecu_storage_copy(void *data, const void *source, uint32_t bytes);
bool ecu_storage_acquire(void);
void ecu_storage_release(void);

#endif /* CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_ */
