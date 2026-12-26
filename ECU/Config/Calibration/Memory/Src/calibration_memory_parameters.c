/*
 * calibration_memory_parameters.c
 *
 *  Created on: Dec 26, 2026
 */

#ifdef CORE_CM7
#include "calibration_memory_private.h"
#include <stddef.h>

typedef error_t (*ecu_calibration_parameter_read_t)(uint32_t offset, void *data, uint32_t bytes);
typedef error_t (*ecu_calibration_parameter_write_t)(uint32_t offset, const void *data, uint32_t bytes);

typedef struct {
    void *data;
    uint32_t size;
    uint32_t write_offset;
    ecu_calibration_parameter_read_t read;
    ecu_calibration_parameter_write_t write;
}ecu_calibration_parameter_page_t;

extern ecu_config_global_engine_t ecu_config_global_engine;

#define PARAMETER_PAGE_DATA(member) \
    .data = &ecu_config_global_engine.member, \
    .size = sizeof(ecu_config_global_engine.member)

static const ecu_calibration_parameter_page_t pages[ECU_CALIBRATION_PARAMETER_MAX] = {
    [ECU_CALIBRATION_PARAMETER_ENGINE] = {
        PARAMETER_PAGE_DATA(calibration.cylinders),
        .write_offset = offsetof(ecu_config_cylinders_t, setup),
    },
    [ECU_CALIBRATION_PARAMETER_AIR] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.air_calc_model),
    },
    [ECU_CALIBRATION_PARAMETER_IAT] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.iat_model),
    },
    [ECU_CALIBRATION_PARAMETER_ECT] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.ect_model),
    },
    [ECU_CALIBRATION_PARAMETER_IDLE] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.idle),
    },
    [ECU_CALIBRATION_PARAMETER_INJECTION] = {
        PARAMETER_PAGE_DATA(timings.injection),
    },
    [ECU_CALIBRATION_PARAMETER_IGNITION] = {
        PARAMETER_PAGE_DATA(timings.ignition),
    },
    [ECU_CALIBRATION_PARAMETER_STARTUP] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.startup),
    },
    [ECU_CALIBRATION_PARAMETER_ETC] = {
        PARAMETER_PAGE_DATA(modules.etc),
    },
    [ECU_CALIBRATION_PARAMETER_STEPPER] = {
        PARAMETER_PAGE_DATA(devs.stepper),
    },
};

error_t ecu_calibration_memory_parameter_access(ecu_calibration_parameter_t parameter,
    uint32_t offset, void *response, const void *argument, uint32_t bytes)
{
  const ecu_calibration_parameter_page_t *page;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)parameter >= ECU_CALIBRATION_PARAMETER_MAX, err = E_PARAM);
    page = &pages[parameter];
    BREAK_IF_ACTION(page->size == 0u, err = E_NOTSUPPORT);
    if(bytes == 0u) {
      BREAK_IF_ACTION(response == NULL, err = E_PARAM);
      memcpy(response, &page->size, sizeof(page->size));
      break;
    }

    BREAK_IF_ACTION(offset > page->size || bytes > page->size - offset, err = E_PARAM);
    BREAK_IF_ACTION(argument == NULL && response == NULL, err = E_PARAM);
    BREAK_IF_ACTION(argument != NULL && offset < page->write_offset, err = E_INVALACT);

    if(page->data != NULL) {
      if(argument != NULL) {
        memcpy((uint8_t *)page->data + offset, argument, bytes);
      } else {
        memcpy(response, (const uint8_t *)page->data + offset, bytes);
      }
    } else if(argument != NULL) {
      BREAK_IF_ACTION(page->write == NULL, err = E_INVALACT);
      err = page->write(offset, argument, bytes);
    } else {
      BREAK_IF_ACTION(page->read == NULL, err = E_INVALACT);
      err = page->read(offset, response, bytes);
    }

  } while(0);

  return err;
}
#endif /* CORE_CM7 */
