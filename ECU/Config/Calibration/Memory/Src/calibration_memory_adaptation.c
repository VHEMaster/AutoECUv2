#ifdef CORE_CM7
#include "calibration_memory_private.h"
#include "config_adaptation.h"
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

STATIC_ASSERT(sizeof(ecu_adaptation_header_t) == 284u, "Virtual adaptation header");

static struct {
    uint32_t common;
    uint32_t bank[CALCDATA_ADAPTATION_BANK_MAX][ECU_BANK_MAX];
    uint32_t cylinder[CALCDATA_ADAPTATION_CYLINDER_MAX][ECU_CYLINDER_MAX];
}revisions;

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

static error_t adaptation_resolve(ecu_calibration_memory_address_t address, ecu_adaptation_page_t *page)
{
  ecu_config_engine_calibration_t *cal = &ecu_config_global_engine.calibration;
  ecu_config_adaptations_t *bindings = &cal->calcdata.adaptations;
  ecu_calibration_memory_view_t base;
  ecu_calibration_memory_address_t target = {0};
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
          settings.inherit_axes != page->config->inherit_axes, err = E_INVALACT);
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

static error_t adaptation_execute(const ecu_adaptation_request_t *request)
{
  ecu_adaptation_page_t page;
  error_t err;

  do {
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
    ecu_storage_release();
  }
}

error_t ecu_adaptation_access(ecu_calibration_memory_address_t address, uint32_t offset,
    void *response, const void *argument, uint32_t bytes)
{
  ecu_adaptation_page_t page;
  error_t err;

  do {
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
