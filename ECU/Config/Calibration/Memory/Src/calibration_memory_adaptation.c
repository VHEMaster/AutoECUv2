#ifdef CORE_CM7
#include "calibration_memory_private.h"
#include "config_adaptation.h"
#include "core.h"
#include "config_storage.h"
#include "config_tables.h"
#include <stddef.h>
#include <float.h>

extern ecu_config_global_engine_t ecu_config_global_engine;

typedef struct {
    uint32_t revision;
    ecu_config_adaptation_t settings;
}ecu_adaptation_header_t;

typedef struct {
    ecu_config_adaptation_t *config;
    ecu_adaptation_view_t data;
    const float *x;
    const float *y;
    float *base;
    uint32_t *revision;
}ecu_adaptation_page_t;

STATIC_ASSERT(sizeof(ecu_adaptation_header_t) == 276u, "Virtual adaptation header");

typedef struct {
    uint32_t common;
    uint32_t bank[CALCDATA_ADAPTATION_BANK_MAX][ECU_BANK_MAX];
    uint32_t cylinder[CALCDATA_ADAPTATION_CYLINDER_MAX][ECU_CYLINDER_MAX];
    uint32_t base[2];
}ecu_adaptation_revisions_t;

typedef struct {
    ecu_storage_status_t storage;
    uint32_t result;
    uint32_t skipped;
    ecu_adaptation_revisions_t revisions;
}ecu_adaptation_status_t;

STATIC_ASSERT(sizeof(ecu_adaptation_status_t) == ECU_CALIBRATION_STATUS_SIZE, "Adaptation runtime status");

static ecu_adaptation_revisions_t revisions;
static uint32_t skipped;

typedef struct {
    ecu_calibration_memory_address_t address;
    uint32_t offset;
    uint32_t bytes;
    uint8_t data[ECU_CALIBRATION_MEMORY_BYTES_MAX];
}ecu_adaptation_request_t;

static BSS_SECTION struct {
    ecu_adaptation_request_t items[2];
    uint32_t head;
    uint32_t tail;
    ATOMIC_LOCK_TYPE producer;
    error_t result;
}queue;

bool ecu_adaptation_pending(void)
{
  return ATOMIC_LOAD(queue.head) != ATOMIC_LOAD(queue.tail);
}

static error_t adaptation_enqueue(ecu_calibration_memory_address_t address, uint32_t offset,
    const void *argument, uint32_t bytes)
{
  uint32_t head;
  ecu_adaptation_request_t *request;
  error_t err = E_OK;

  RETURN_IF(!bytes || bytes > ECU_CALIBRATION_MEMORY_BYTES_MAX, E_PARAM);
  RETURN_IF(!ATOMIC_TRY_LOCK(queue.producer), E_AGAIN);
  do {
    head = ATOMIC_LOAD(queue.head);
    BREAK_IF_ACTION(head - ATOMIC_LOAD(queue.tail) >= ITEMSOF(queue.items), err = E_AGAIN);
    request = &queue.items[head % ITEMSOF(queue.items)];
    request->address = address;
    request->offset = offset;
    request->bytes = bytes;
    memcpy(request->data, argument, bytes);
    ATOMIC_STORE(queue.head, head + 1u);
  } while(0);
  ATOMIC_RELEASE(queue.producer);

  return err;
}

static error_t adaptation_inherit(ecu_adaptation_page_t *page)
{
  ecu_config_engine_calibration_t *cal = &ecu_config_global_engine.calibration;
  ecu_calibration_memory_view_t base;
  ecu_calibration_memory_address_t target = {0};
  error_t err;

  do {
    BREAK_IF_ACTION((uint32_t)page->config->base >= CALCDATA_TABLE_COMMON_MAX, err = E_BADVALUE);
    target.bitfield.type = ECU_CALIBRATION_MEMORY_TYPE_TABLE_COMMON;
    target.bitfield.index = page->config->base;
    err = ecu_calibration_memory_resolve(target, cal, &base);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(base.header.size_x != page->data.size || base.header.size_y != page->data.size ||
        base.values == NULL || base.axis_x == NULL || base.axis_y == NULL, err = E_INVALACT);
    page->x = base.axis_x;
    page->y = base.axis_y;
    page->base = (float *)base.values;
  } while(0);

  return err;
}

static error_t adaptation_resolve(ecu_calibration_memory_address_t address, ecu_adaptation_page_t *page)
{
  ecu_config_engine_calibration_t *cal = &ecu_config_global_engine.calibration;
  ecu_config_adaptations_t *bindings = &cal->calcdata.adaptations;
  uint32_t id = address.bitfield.index;
  uint32_t instance = address.bitfield.instance;
  error_t err;

  do {
    err = ecu_calibration_memory_address_validate(address);
    BREAK_IF(err != E_OK);
    switch(address.bitfield.type) {
      case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON:
        page->config = &bindings->common;
        page->revision = &revisions.common;
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_BANK:
        page->config = &bindings->bank[id][instance];
        page->revision = &revisions.bank[id][instance];
        break;
      case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_CYLINDER:
        page->config = &bindings->cylinder[id][instance];
        page->revision = &revisions.cylinder[id][instance];
        break;
      default:
        return E_PARAM;
    }
    err = ecu_adaptation_get(&ecu_config_global_engine.runtime.corrections,
        page->config->calibration_table_index, &page->data);
    BREAK_IF(err != E_OK);
    page->x = page->config->axis_x;
    page->y = page->config->axis_y;
    page->base = NULL;
    BREAK_IF(!page->config->inherit_axes);
    err = adaptation_inherit(page);
  } while(0);

  return err;
}

static error_t adaptation_read(const ecu_adaptation_page_t *page, uint32_t offset, void *response, uint32_t bytes)
{
  ecu_adaptation_header_t header;
  const ecu_adaptation_view_t *data = &page->data;
  const void *parts[] = { &header, data->value, data->confirmation, data->total_time, data->confirmed_time };
  uint32_t length = data->size * data->size * sizeof(float);
  uint32_t size = sizeof(header) + 4u * length;
  uint32_t chunk;
  uint8_t *out = response;

  RETURN_IF(response == NULL || offset > size || bytes > size - offset, E_PARAM);
  if(bytes == 0u) {
    memcpy(response, &size, sizeof(size));
    return E_OK;
  }

  if(offset < sizeof(header)) {
    header.revision = *page->revision;
    header.settings = *page->config;
    memcpy(header.settings.axis_x, page->x, data->size * sizeof(float));
    memcpy(header.settings.axis_y, page->y, data->size * sizeof(float));
  }
  for(uint32_t i = 0; i < ITEMSOF(parts) && bytes; i++) {
    uint32_t part = i ? length : sizeof(header);

    if(offset >= part) {
      offset -= part;
      continue;
    }
    chunk = MIN(bytes, part - offset);
    memcpy(out, (const uint8_t *)parts[i] + offset, chunk);
    out += chunk;
    offset = 0;
    bytes -= chunk;
  }

  return E_OK;
}

static error_t adaptation_write(ecu_adaptation_page_t *page, uint32_t offset, const void *argument, uint32_t bytes)
{
  ecu_adaptation_view_t *data = &page->data;
  ecu_config_adaptation_t settings;
  uint32_t length = data->size * data->size * sizeof(float);
  float value;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(!bytes || (offset | bytes) % sizeof(float), err = E_PARAM);
    if(offset < sizeof(ecu_adaptation_header_t)) {
      BREAK_IF_ACTION(offset < sizeof(uint32_t) || bytes > sizeof(ecu_adaptation_header_t) - offset, err = E_PARAM);
      settings = *page->config;
      memcpy((uint8_t *)&settings + offset - sizeof(uint32_t), argument, bytes);
      BREAK_IF_ACTION(!(settings.confirmed_threshold >= 0 && settings.confirmed_threshold <= 1 &&
          settings.cell_window >= 0 && settings.cell_window <= 1), err = E_PARAM);
      BREAK_IF_ACTION(settings.base != page->config->base || settings.type != page->config->type ||
          settings.calibration_table_index != page->config->calibration_table_index ||
          settings.inherit_axes > 1u, err = E_INVALACT);
      if(settings.inherit_axes != page->config->inherit_axes) {
        BREAK_IF_ACTION(offset != offsetof(ecu_adaptation_header_t, settings.inherit_axes) ||
            bytes != sizeof(settings.inherit_axes), err = E_PARAM);
        if(settings.inherit_axes) {
          err = adaptation_inherit(page);
          BREAK_IF(err != E_OK);
        } else if(settings.axis_x[0] == settings.axis_x[1]) {
          memcpy(settings.axis_x, page->x, data->size * sizeof(float));
          memcpy(settings.axis_y, page->y, data->size * sizeof(float));
        }
        (*page->revision)++;
      }
      if(offset + bytes > offsetof(ecu_adaptation_header_t, settings.axis_x)) {
        BREAK_IF_ACTION(settings.inherit_axes, err = E_INVALACT);
        err = ecu_calibration_tables_validate_axis(settings.axis_x, data->size);
        BREAK_IF(err != E_OK);
        err = ecu_calibration_tables_validate_axis(settings.axis_y, data->size);
        BREAK_IF(err != E_OK);
      }
      *page->config = settings;
      ecu_storage_changed(page->config, sizeof(settings));
    } else {
      offset -= sizeof(ecu_adaptation_header_t);
      BREAK_IF_ACTION(offset >= length || bytes > length - offset, err = E_INVALACT);
      for(uint32_t i = 0; i < bytes; i += sizeof(value)) {
        memcpy(&value, (const uint8_t *)argument + i, sizeof(value));
        BREAK_IF_ACTION(!(value >= -FLT_MAX && value <= FLT_MAX), err = E_PARAM);
        BREAK_IF_ACTION(page->config->type == CALCDATA_CALIBRATION_TYPE_MULTIPLICATIVE && value <= -1.0f, err = E_PARAM);
      }
      BREAK_IF(err != E_OK);
      memcpy((uint8_t *)data->value + offset, argument, bytes);
      ecu_adaptation_reset(data, offset / sizeof(float), bytes / sizeof(float), false);
      ecu_storage_changed(data->value, length);
    }
  } while(0);

  return err;
}

static error_t adaptation_control(ecu_calibration_memory_address_t address, uint32_t offset,
    void *response, const void *argument, uint32_t bytes)
{
  ecu_adaptation_status_t status;
  uint32_t size = sizeof(status);
  error_t err = E_OK;

  do {
    if(argument != NULL) {
      BREAK_IF_ACTION(offset || bytes != sizeof(ecu_calibration_request_t), err = E_PARAM);
      err = adaptation_enqueue(address, offset, argument, bytes);
      break;
    }
    BREAK_IF_ACTION(response == NULL || offset > size || bytes > size - offset, err = E_PARAM);
    if(bytes == 0) {
      memcpy(response, &size, sizeof(size));
    } else {
      ecu_storage_status(&status.storage);
      status.result = ecu_adaptation_pending() ? E_AGAIN : queue.result;
      status.skipped = skipped;
      status.revisions = revisions;
      memcpy(response, (uint8_t *)&status + offset, bytes);
    }
  } while(0);

  return err;
}

static error_t adaptation_reset_group(ecu_calibration_memory_address_t address, bool group)
{
  ecu_adaptation_page_t page;
  uint32_t count = 1;
  error_t err;

  do {
    err = ecu_calibration_memory_address_validate(address);
    BREAK_IF(err != E_OK);
    if(group) {
      err = ecu_calibration_memory_get_instances(address.bitfield.type, &count);
      BREAK_IF(err != E_OK);
    }
    for(uint32_t i = 0; i < count; i++) {
      if(group) {
        address.bitfield.instance = i;
      }
      err = adaptation_resolve(address, &page);
      BREAK_IF(err != E_OK);
      err = ecu_adaptation_reset(&page.data, 0, page.data.size * page.data.size, true);
      BREAK_IF(err != E_OK);
      (*page.revision)++;
      ecu_storage_changed(page.data.value, sizeof(float));
    }
  } while(0);

  return err;
}

void ecu_adaptation_axis_changed(const float *axis)
{
  const ecu_config_adaptations_t *bindings = &ecu_config_global_engine.calibration.calcdata.adaptations;
  ecu_adaptation_page_t page;
  ecu_calibration_memory_address_t address = {0};

  address.bitfield.type = ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_BANK;
  for(uint32_t i = 0; i < CALCDATA_ADAPTATION_BANK_MAX; i++) {
    address.bitfield.index = i;
    for(uint32_t j = 0; j < ECU_BANK_MAX; j++) {
      address.bitfield.instance = j;
      if(bindings->bank[i][j].inherit_axes && adaptation_resolve(address, &page) == E_OK &&
          (page.x == axis || page.y == axis)) {
        (*page.revision)++;
      }
    }
  }
}

uint32_t ecu_adaptation_base_revision(ecu_config_calcdata_table_common_t id)
{
  switch(id) {
    case CALCDATA_TABLE_VE_MAP:
      return revisions.base[0];
    case CALCDATA_TABLE_VE_TPS:
      return revisions.base[1];
    default:
      return 0;
  }
}

static error_t adaptation_merge(ecu_calibration_memory_address_t address, bool group, bool commit)
{
  ecu_adaptation_page_t pages[ECU_CYLINDER_MAX];
  const ecu_config_cylinders_t *topology;
  uint32_t selected = address.bitfield.instance;
  uint32_t count, cells;
  float correction, residual, value;
  bool multiply;
  error_t err;

  core_get_topology(&topology);
  switch(address.bitfield.type) {
    case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_BANK:
      count = topology->banks_count;
      break;
    case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_CYLINDER:
      count = topology->cylinders_count;
      break;
    case ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON:
      count = 1;
      break;
    default:
      return E_PARAM;
  }
  RETURN_IF(selected >= count || count > ITEMSOF(pages), E_PARAM);

  for(uint32_t i = 0; i < count; i++) {
    address.bitfield.instance = i;
    err = adaptation_resolve(address, &pages[i]);
    RETURN_IF(err != E_OK, err);
    RETURN_IF(!pages[i].base || pages[i].config->type == CALCDATA_CALIBRATION_TYPE_NONE, E_NOTSUPPORT);
    RETURN_IF(pages[i].base != pages[0].base || pages[i].config->type != pages[0].config->type, E_INVALACT);
    for(uint32_t j = 0; j < i; j++) {
      RETURN_IF(pages[i].data.value == pages[j].data.value, E_INVALACT);
    }
  }

  multiply = pages[0].config->type == CALCDATA_CALIBRATION_TYPE_MULTIPLICATIVE;
  cells = pages[0].data.size * pages[0].data.size;
  for(uint32_t cell = 0; cell < cells; cell++) {
    correction = pages[selected].data.value[cell];
    if(group && count > 1) {
      correction = 0.0f;
      for(uint32_t i = 0; i < count; i++) {
        correction += pages[i].data.value[cell];
      }
      correction /= count;
    }
    RETURN_IF(multiply && !(correction > -1.0f), E_BADVALUE);
    value = pages[0].base[cell];
    value = multiply ? value * (1.0f + correction) : value + correction;
    RETURN_IF(!(value >= -FLT_MAX && value <= FLT_MAX), E_BADVALUE);

    for(uint32_t i = 0; i < count; i++) {
      residual = pages[i].data.value[cell] - correction;
      if(multiply) {
        residual /= 1.0f + correction;
      }
      RETURN_IF(!(residual >= -FLT_MAX && residual <= FLT_MAX) || (multiply && residual <= -1.0f), E_BADVALUE);
      if(commit) {
        pages[i].data.value[cell] = residual;
      }
    }
    if(commit) {
      pages[0].base[cell] = value;
    }
  }

  if(commit) {
    for(uint32_t i = 0; i < count; i++) {
      if(group || selected == i) {
        ecu_adaptation_reset(&pages[i].data, 0, cells, false);
      }
      (*pages[i].revision)++;
    }
    if(pages[0].config->base == CALCDATA_TABLE_VE_MAP) {
      revisions.base[0]++;
    } else if(pages[0].config->base == CALCDATA_TABLE_VE_TPS) {
      revisions.base[1]++;
    }
    ecu_storage_applied();
  }

  return E_OK;
}

static error_t adaptation_apply(const ecu_calibration_request_t *request)
{
  ecu_calibration_memory_address_t address = request->address;
  bool all = request->command == ECU_CALIBRATION_COMMAND_APPLY_ALL ||
      request->command == ECU_CALIBRATION_COMMAND_APPLY_ALL_AND_BURN;
  bool group = all || request->command == ECU_CALIBRATION_COMMAND_APPLY_GROUP ||
      request->command == ECU_CALIBRATION_COMMAND_APPLY_GROUP_AND_BURN;
  const ecu_config_adaptations_t *bindings = &ecu_config_global_engine.calibration.calcdata.adaptations;
  error_t err;

  // The same writer owns both passes. Validate every affected cell before mutating any map.
  for(uint32_t pass = 0; pass < 2; pass++) {
    if(!all) {
      err = adaptation_merge(address, group, pass != 0);
      RETURN_IF(err != E_OK, err);
      continue;
    }

    address.value = 0;
    for(uint32_t type = ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON;
        type <= ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_CYLINDER; type++) {
      uint32_t count;

      if(type == ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON &&
          bindings->common.calibration_table_index == ECU_CONFIG_CALIBRATION_TABLE_NONE) {
        continue;
      }
      address.bitfield.type = type;
      err = ecu_calibration_memory_get_count(type, &count);
      RETURN_IF(err != E_OK, err);
      for(uint32_t i = 0; i < count; i++) {
        address.bitfield.index = i;
        err = adaptation_merge(address, true, pass != 0);
        if(err == E_NOTSUPPORT) {
          if(!pass) {
            skipped++;
          }
          continue;
        }
        RETURN_IF(err != E_OK, err);
      }
    }
  }

  return E_OK;
}

static error_t adaptation_command(const ecu_calibration_request_t *request)
{
  ecu_config_engine_calibration_t *cal = &ecu_config_global_engine.calibration;
  ecu_config_corrections_t *data = &ecu_config_global_engine.runtime.corrections;
  ecu_calibration_memory_address_t address = request->address;
  error_t err = E_OK;

  skipped = 0;
  switch(request->command) {
    case ECU_CALIBRATION_COMMAND_APPLY:
    case ECU_CALIBRATION_COMMAND_APPLY_AND_BURN:
    case ECU_CALIBRATION_COMMAND_APPLY_GROUP:
    case ECU_CALIBRATION_COMMAND_APPLY_GROUP_AND_BURN:
    case ECU_CALIBRATION_COMMAND_APPLY_ALL:
    case ECU_CALIBRATION_COMMAND_APPLY_ALL_AND_BURN:
      err = adaptation_apply(request);
      BREAK_IF(err != E_OK);
      if(request->command == ECU_CALIBRATION_COMMAND_APPLY_AND_BURN ||
          request->command == ECU_CALIBRATION_COMMAND_APPLY_GROUP_AND_BURN ||
          request->command == ECU_CALIBRATION_COMMAND_APPLY_ALL_AND_BURN) {
        err = ecu_storage_start(ECU_STORAGE_PAGE, data, sizeof(*data));
        if(err == E_AGAIN) {
          // Apply has already committed in RAM. Do not replay it on a busy flash lock.
          err = E_BUSY;
        }
      }
      break;
    case ECU_CALIBRATION_COMMAND_BURN:
      err = ecu_calibration_memory_address_validate(address);
      BREAK_IF(err != E_OK);
      if(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER) {
        err = ecu_calibration_parameter_burn(address.bitfield.index);
      } else if(address.bitfield.type >= ECU_CALIBRATION_MEMORY_TYPE_ADAPTATION_COMMON) {
        err = ecu_storage_start(ECU_STORAGE_PAGE, data, sizeof(*data));
      } else {
        err = ecu_storage_start(ECU_STORAGE_PAGE, &cal->tables, sizeof(cal->tables));
      }
      break;
    case ECU_CALIBRATION_COMMAND_BURN_ALL:
      err = ecu_storage_start(ECU_STORAGE_ALL, NULL, 0);
      break;
    case ECU_CALIBRATION_COMMAND_RESET:
    case ECU_CALIBRATION_COMMAND_RESET_GROUP:
      err = adaptation_reset_group(address, request->command == ECU_CALIBRATION_COMMAND_RESET_GROUP);
      break;
    case ECU_CALIBRATION_COMMAND_RESET_ALL:
      memset(data, 0, sizeof(*data));
      ecu_storage_changed(data, sizeof(*data));
      revisions.common++;
      for(uint32_t i = 0; i < CALCDATA_ADAPTATION_BANK_MAX; i++) {
        for(uint32_t j = 0; j < ECU_BANK_MAX; j++) {
          revisions.bank[i][j]++;
        }
      }
      for(uint32_t i = 0; i < CALCDATA_ADAPTATION_CYLINDER_MAX; i++) {
        for(uint32_t j = 0; j < ECU_CYLINDER_MAX; j++) {
          revisions.cylinder[i][j]++;
        }
      }
      break;
    default:
      err = E_NOTSUPPORT;
      break;
  }

  return err;
}

static error_t adaptation_execute(const ecu_adaptation_request_t *request)
{
  ecu_adaptation_page_t page;
  error_t err;

  do {
    if(request->address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_CONTROL) {
      ecu_calibration_request_t command;

      memcpy(&command, request->data, sizeof(command));
      err = adaptation_command(&command);
      break;
    }
    err = adaptation_resolve(request->address, &page);
    BREAK_IF(err != E_OK);
    err = adaptation_write(&page, request->offset, request->data, request->bytes);
  } while(0);

  return err;
}

void ecu_adaptation_process(void)
{
  uint32_t tail;
  error_t err;

  // Bound work per SlowLoop and retain the head request while Flash owns the data.
  if(ecu_adaptation_pending() && ecu_storage_acquire()) {
    tail = ATOMIC_LOAD(queue.tail);
    err = adaptation_execute(&queue.items[tail % ITEMSOF(queue.items)]);
    if(err != E_AGAIN) {
      queue.result = err;
      ATOMIC_STORE(queue.tail, tail + 1u);
    }
    if(!ecu_storage_active()) {
      ecu_storage_release();
    }
  }
}

error_t ecu_adaptation_access(ecu_calibration_memory_address_t address, uint32_t offset,
    void *response, const void *argument, uint32_t bytes)
{
  ecu_adaptation_page_t page;
  error_t err;

  do {
    if(address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_CONTROL) {
      err = adaptation_control(address, offset, response, argument, bytes);
      break;
    }
    err = adaptation_resolve(address, &page);
    BREAK_IF(err != E_OK);
    if(argument != NULL) {
      err = adaptation_enqueue(address, offset, argument, bytes);
    } else {
      BREAK_IF_ACTION(ecu_adaptation_pending(), err = E_AGAIN);
      err = adaptation_read(&page, offset, response, bytes);
    }
  } while(0);

  return err;
}
#endif /* CORE_CM7 */
