#ifdef CORE_CM7
#include "config_storage.h"

#include "powermoding.h"
#include "calibration_memory.h"

typedef struct {
    const ecu_config_generic_config_t *config;
    uint32_t count;
    uint32_t modified;
    uint32_t pending;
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


#define BASE_SECTION FLASH_SECTION_TYPE_CALIBRATION_TABLES
#define ADAPTATION_SECTION FLASH_SECTION_TYPE_RUNTIME_CORRECTIONS

static struct {
    ecu_storage_status_t status;
    uint32_t generation;
    uint32_t total;
    uint32_t completed;
    uint32_t section;
    uint32_t pair_step;
    bool restoring;
}storage;

// A paired write commits both primary sections before touching either backup.
// If power failed between them, reload both backups before starting CalcData.
bool ecu_storage_restore_pair(ecu_config_global_runtime_ctx_t *ctx, bool valid)
{
  uint32_t generation = valid ? flash_read_generation() : 0;
  const ecu_config_generic_config_t *base = sections[BASE_SECTION].config;
  const ecu_config_generic_config_t *adaptation = sections[ADAPTATION_SECTION].config;

  if(ctx->op_req_ctx.flash_section_type == BASE_SECTION) {
    storage.generation = generation;
  } else if(ctx->op_req_ctx.flash_section_type == ADAPTATION_SECTION) {
    if(storage.generation != generation && !storage.restoring) {
      storage.restoring = true;
      flash_select_copy(FLASH_COPY_BACKUP, 0);
      ctx->op_type_index = ECU_CONFIG_TYPE_CALIBRATION;
      ctx->op_index_max = ctx->calibrations_count;
      ctx->op_index = ECU_CONFIG_CALIB_TYPE_TABLES;
      ctx->op_instance = 0;
      ctx->op_instance_max = 1;
      return false;
    }
    if(storage.generation != generation) {
      base->get_default_cfg_func(0, base->data_ptr);
      memset(adaptation->data_ptr, 0, adaptation->data_size);
      storage.generation = 0;
    }
    storage.restoring = false;
    flash_select_copy(FLASH_COPY_BOTH, 0);
  }

  return true;
}

void ecu_storage_applied(void)
{
  storage.status.applied = true;
  sections[BASE_SECTION].modified = 1;
  sections[ADAPTATION_SECTION].modified = 1;
}

bool ecu_storage_active(void)
{
  return storage.status.active;
}

void ecu_storage_status(ecu_storage_status_t *status)
{
  *status = storage.status;
  status->adaptations_dirty = sections[ADAPTATION_SECTION].modified != 0;
  for(uint32_t i = 0; i < ITEMSOF(sections); i++) {
    if(i != ADAPTATION_SECTION && sections[i].modified) {
      status->configuration_dirty = true;
      break;
    }
  }
}

static bool storage_select(uint32_t type, ecu_storage_scope_t scope, const void *page, uint32_t size)
{
  const ecu_config_storage_t *config = sections[FLASH_SECTION_TYPE_STORAGE].config->data_ptr;

  if(scope == ECU_STORAGE_SHUTDOWN) {
    if(storage.status.applied && (type == BASE_SECTION || type == ADAPTATION_SECTION)) {
      return config->save_applied_calibrations_on_shutdown;
    }
    return type == ADAPTATION_SECTION ? config->save_adaptations_on_shutdown : config->save_configuration_on_shutdown;
  }
  if(scope == ECU_STORAGE_PAGE) {
    return storage_instances(&sections[type], page, size) != 0;
  }
  return true;
}

// Caller owns writer. Keep the selected payloads stable through DMA and CRC verification.
error_t ecu_storage_start(ecu_storage_scope_t scope, const void *page, uint32_t size)
{
  error_t err = E_OK;
  bool pair = storage.status.applied && (storage_select(BASE_SECTION, scope, page, size) ||
      storage_select(ADAPTATION_SECTION, scope, page, size));

  do {
    BREAK_IF_ACTION(storage.status.active, err = E_AGAIN);
    storage.section = 0;
    storage.completed = 0;
    storage.pair_step = 0;
    storage.total = pair ? 4u : 0u;
    for(uint32_t i = 0; i < ITEMSOF(sections); i++) {
      ecu_storage_section_t *section = &sections[i];

      section->pending = 0;
      if((i == BASE_SECTION || i == ADAPTATION_SECTION) && storage.status.applied) {
        continue;
      }
      if(section->modified && storage_select(i, scope, page, size)) {
        section->pending = section->modified;
        storage.total += __builtin_popcount(section->pending);
      }
    }
    storage.status.progress = 100;
    storage.status.result = E_OK;
    BREAK_IF(storage.total == 0);
    err = flash_lock();
    BREAK_IF(err != E_OK);
    storage.status.progress = 0;
    storage.status.active = true;
    storage.status.result = E_AGAIN;
    if(pair) {
      storage.pair_step = 1;
      storage.generation++;
    }
  } while(0);

  return err;
}

static error_t storage_write(uint32_t type, uint32_t instance, flash_copy_t copy)
{
  const ecu_config_generic_config_t *config = sections[type].config;
  uint32_t generation = type == BASE_SECTION || type == ADAPTATION_SECTION ? storage.generation : 0;

  flash_select_copy(copy, generation);
  return flash_section_write(type, instance, config->versions_count - 1u,
      (const uint8_t *)config->data_ptr + config->data_size * instance, config->data_size);
}

static void storage_shutdown(void)
{
  static bool armed;
  ecu_powermoding_mode_t mode;
  error_t err;

  do {
    err = powermoding_mode_get(&mode);
    BREAK_IF(err != E_OK);
    if(mode > POWERMODING_MODE_AWAKE) {
      armed = true;
      break;
    }
    BREAK_IF(!armed || mode != POWERMODING_MODE_AWAKE || ecu_adaptation_pending() || !ecu_storage_acquire());
    err = ecu_storage_start(ECU_STORAGE_SHUTDOWN, NULL, 0);
    if(!storage.status.active) {
      ecu_storage_release();
    }
    armed = err == E_AGAIN;
  } while(0);
}

void ecu_storage_loop(void)
{
  ecu_storage_section_t *section;
  uint32_t instance;
  error_t err = E_OK;

  if(!storage.status.active) {
    storage_shutdown();
    return;
  }

  if(storage.pair_step) {
    err = storage_write(storage.pair_step & 1u ? BASE_SECTION : ADAPTATION_SECTION, 0,
        storage.pair_step <= 2 ? FLASH_COPY_PRIMARY : FLASH_COPY_BACKUP);
    if(err == E_OK && ++storage.pair_step > 4) {
      storage.pair_step = 0;
      storage.status.applied = false;
      sections[BASE_SECTION].modified = 0;
      sections[ADAPTATION_SECTION].modified = 0;
    }
  } else {
    while(storage.section < ITEMSOF(sections) && !sections[storage.section].pending) {
      storage.section++;
    }
    if(storage.section >= ITEMSOF(sections)) {
      err = E_INVALACT;
    } else {
      section = &sections[storage.section];
      instance = __builtin_ctz(section->pending);
      err = storage_write(storage.section, instance, FLASH_COPY_BOTH);
      if(err == E_OK) {
        section->modified &= ~(1u << instance);
        section->pending &= ~(1u << instance);
      }
    }
  }

  if(err == E_OK) {
    storage.status.progress = ++storage.completed * 100u / storage.total;
  }
  if(err != E_AGAIN && (err != E_OK || storage.completed == storage.total)) {
    storage.status.result = err;
    storage.status.active = false;
    flash_unlock();
    ecu_storage_release();
  }
}
#endif /* CORE_CM7 */
