#ifdef CORE_CM7
#include "config_storage.h"

typedef struct {
    const ecu_config_generic_config_t *config;
    uint32_t count;
    uint32_t modified;
}ecu_storage_section_t;

static BSS_SECTION ecu_storage_section_t sections[FLASH_SECTION_TYPE_MAX];
static ATOMIC_LOCK_TYPE writer;

bool ecu_storage_acquire(void)
{
  return ATOMIC_TRY_LOCK(writer);
}

void ecu_storage_release(void)
{
  ATOMIC_RELEASE(writer);
}

void ecu_storage_register(const ecu_config_generic_config_t *config, uint32_t count)
{
  ecu_storage_section_t *section = &sections[config->flash_section_type];

  section->config = config;
  section->count = count;
  section->modified = 0;
}

// A parameter page can span multiple instances of the same section.
static uint32_t storage_instances(const ecu_storage_section_t *section, const void *data, uint32_t bytes)
{
  const ecu_config_generic_config_t *config = section->config;
  uint32_t mask = 0;

  for(uint32_t i = 0; i < section->count; i++) {
    uintptr_t start = (uintptr_t)config->data_ptr + i * config->data_size;

    if((uintptr_t)data < start + config->data_size && (uintptr_t)data + bytes > start) {
      mask |= 1u << i;
    }
  }

  return mask;
}

void ecu_storage_changed(const void *data, uint32_t bytes)
{
  for(uint32_t i = 0; i < ITEMSOF(sections); i++) {
    sections[i].modified |= storage_instances(&sections[i], data, bytes);
  }
}

error_t ecu_storage_copy(void *data, const void *source, uint32_t bytes)
{
  RETURN_IF(!ecu_storage_acquire(), E_AGAIN);
  if(memcmp(data, source, bytes) != 0) {
    memcpy(data, source, bytes);
    ecu_storage_changed(data, bytes);
  }
  ecu_storage_release();

  return E_OK;
}
#endif /* CORE_CM7 */
