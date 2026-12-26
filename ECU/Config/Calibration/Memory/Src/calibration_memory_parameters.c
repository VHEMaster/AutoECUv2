/*
 * calibration_memory_parameters.c
 *
 *  Created on: Dec 26, 2026
 */

#ifdef CORE_CM7
#include "calibration_memory_private.h"

static const ecu_calibration_parameter_page_t *pages[ECU_CALIBRATION_PARAMETER_MAX];

error_t ecu_calibration_memory_register_page(ecu_calibration_parameter_t parameter,
    const ecu_calibration_parameter_page_t *page)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)parameter >= ECU_CALIBRATION_PARAMETER_MAX || page == NULL, err = E_PARAM);
    BREAK_IF_ACTION(page->size == 0u || page->read == NULL, err = E_PARAM);
    BREAK_IF_ACTION(pages[parameter] != NULL, err = E_EXISTS);
    pages[parameter] = page;

  } while(0);

  return err;
}

error_t ecu_calibration_memory_parameter_access(ecu_calibration_parameter_t parameter,
    uint32_t offset, void *response, const void *argument, uint32_t bytes)
{
  const ecu_calibration_parameter_page_t *page;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION((uint32_t)parameter >= ECU_CALIBRATION_PARAMETER_MAX, err = E_PARAM);
    page = pages[parameter];
    BREAK_IF_ACTION(page == NULL, err = E_NOTSUPPORT);
    if(bytes == 0u) {
      BREAK_IF_ACTION(response == NULL, err = E_PARAM);
      memcpy(response, &page->size, sizeof(page->size));
      break;
    }

    BREAK_IF_ACTION(offset > page->size || bytes > page->size - offset, err = E_PARAM);
    if(argument != NULL) {
      BREAK_IF_ACTION(page->write == NULL, err = E_INVALACT);
      err = page->write(offset, argument, bytes);
    } else {
      err = page->read(offset, response, bytes);
    }

  } while(0);

  return err;
}
#endif /* CORE_CM7 */
