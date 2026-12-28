#ifndef CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_
#define CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_

#include "config_global.h"

typedef enum {
  ECU_STORAGE_PAGE,
  ECU_STORAGE_ALL,
  ECU_STORAGE_SHUTDOWN
}ecu_storage_scope_t;

typedef struct {
    uint32_t active;
    uint32_t progress;
    uint32_t result;
    uint32_t configuration_dirty;
    uint32_t adaptations_dirty;
    uint32_t applied;
}ecu_storage_status_t;

error_t ecu_storage_start(ecu_storage_scope_t scope, const void *page, uint32_t size);
void ecu_storage_loop(void);
void ecu_storage_applied(void);
bool ecu_storage_active(void);
void ecu_storage_status(ecu_storage_status_t *status);
bool ecu_storage_restore_pair(ecu_config_global_runtime_ctx_t *ctx, bool valid);
void ecu_storage_register(const ecu_config_generic_config_t *config, uint32_t count);
void ecu_storage_changed(const void *data, uint32_t bytes);
error_t ecu_storage_copy(void *data, const void *source, uint32_t bytes);
bool ecu_storage_acquire(void);
void ecu_storage_release(void);

#endif /* CONFIG_GLOBAL_INC_CONFIG_STORAGE_H_ */
