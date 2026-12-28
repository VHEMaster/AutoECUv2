/*
 * calibration_memory_parameters.c
 *
 *  Created on: Dec 26, 2026
 */

#ifdef CORE_CM7
#ifdef CORE_CM7
#include "config_storage.h"
#endif
#include "calibration_memory_private.h"
#include <stddef.h>

typedef error_t (*ecu_calibration_parameter_read_t)(uint32_t offset, void *data, uint32_t bytes);
typedef error_t (*ecu_calibration_parameter_write_t)(uint32_t offset, const void *data, uint32_t bytes);

typedef struct {
    void *data;
    uint32_t size;
    ecu_calibration_parameter_read_t read;
    ecu_calibration_parameter_write_t write;
}ecu_calibration_parameter_page_t;

extern ecu_config_global_engine_t ecu_config_global_engine;

#define PARAMETER_PAGE_DATA(member) \
    .data = &ecu_config_global_engine.member, \
    .size = sizeof(ecu_config_global_engine.member)

static const ecu_calibration_parameter_page_t pages[ECU_CALIBRATION_PARAMETER_MAX] = {
    [ECU_CALIBRATION_PARAMETER_STORAGE] = {
        PARAMETER_PAGE_DATA(calibration.storage),
    },
    [ECU_CALIBRATION_PARAMETER_ENGINE] = {
        PARAMETER_PAGE_DATA(calibration.cylinders),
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
    [ECU_CALIBRATION_PARAMETER_IO] = {
        PARAMETER_PAGE_DATA(calibration.io),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_CKP] = {
        PARAMETER_PAGE_DATA(sens.ckp),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_CMP] = {
        PARAMETER_PAGE_DATA(sens.cmp),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_EGT] = {
        PARAMETER_PAGE_DATA(sens.egt),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_MAF] = {
        PARAMETER_PAGE_DATA(sens.maf),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_TPS] = {
        PARAMETER_PAGE_DATA(sens.tps),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_VSS] = {
        PARAMETER_PAGE_DATA(sens.vss),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_APS] = {
        PARAMETER_PAGE_DATA(sens.aps),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_PRESSURE] = {
        PARAMETER_PAGE_DATA(sens.pressure),
    },
    [ECU_CALIBRATION_PARAMETER_SENSOR_TEMPERATURE] = {
        PARAMETER_PAGE_DATA(sens.temperature),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_VVT] = {
        PARAMETER_PAGE_DATA(modules.vvt),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_COOLINGFAN] = {
        PARAMETER_PAGE_DATA(modules.coolingfan),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_IGNPOWER] = {
        PARAMETER_PAGE_DATA(modules.ignpower),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_WGCV] = {
        PARAMETER_PAGE_DATA(modules.wgcv),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_GENERAL_INPUT] = {
        PARAMETER_PAGE_DATA(modules.general_input),
    },
    [ECU_CALIBRATION_PARAMETER_MODULE_GENERAL_OUTPUT] = {
        PARAMETER_PAGE_DATA(modules.general_output),
    },
    [ECU_CALIBRATION_PARAMETER_DEVICE_FLEXIO] = {
        PARAMETER_PAGE_DATA(devs.flexio),
    },
    [ECU_CALIBRATION_PARAMETER_DEVICE_MOTOR] = {
        PARAMETER_PAGE_DATA(devs.motor),
    },
    [ECU_CALIBRATION_PARAMETER_DEVICE_WBO2] = {
        PARAMETER_PAGE_DATA(devs.wbo2),
    },
    [ECU_CALIBRATION_PARAMETER_DEVICE_TCS] = {
        PARAMETER_PAGE_DATA(devs.tcs),
    },
    [ECU_CALIBRATION_PARAMETER_TIMING_BASE] = {
        PARAMETER_PAGE_DATA(timings.base),
    },
    [ECU_CALIBRATION_PARAMETER_TIMING_CYBALANCE] = {
        PARAMETER_PAGE_DATA(timings.cybalance),
    },
    [ECU_CALIBRATION_PARAMETER_TIMING_KNOCKWINDOW] = {
        PARAMETER_PAGE_DATA(timings.knockwindow),
    },
    [ECU_CALIBRATION_PARAMETER_INJECTION_MASS_FAILSAFE] = {
        PARAMETER_PAGE_DATA(calibration.calcdata.setup.injection_mass_failsafe),
    },
    [ECU_CALIBRATION_PARAMETER_POWERMODING] = {
        PARAMETER_PAGE_DATA(calibration.powermoding),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_CAN] = {
        PARAMETER_PAGE_DATA(comm.can),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_SIGNALS] = {
        PARAMETER_PAGE_DATA(comm.signals),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_ROUTER] = {
        PARAMETER_PAGE_DATA(comm.router),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_ISOTP] = {
        PARAMETER_PAGE_DATA(comm.isotp),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_UDS] = {
        PARAMETER_PAGE_DATA(comm.uds),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_OBD2] = {
        PARAMETER_PAGE_DATA(comm.obd2),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_KWP] = {
        PARAMETER_PAGE_DATA(comm.kwp),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_LWIPDRV] = {
        PARAMETER_PAGE_DATA(comm.lwipdrv),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_DOIP] = {
        PARAMETER_PAGE_DATA(comm.doip),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_RS422] = {
        PARAMETER_PAGE_DATA(comm.rs422),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_USB] = {
        PARAMETER_PAGE_DATA(comm.usb),
    },
    [ECU_CALIBRATION_PARAMETER_COMM_TUNERSTUDIO] = {
        PARAMETER_PAGE_DATA(comm.tunerstudio),
    },
};

/* An engine write can span both counts and several cylinder assignments. */
static error_t engine_write_validate(uint32_t offset, const void *argument, uint32_t bytes)
{
  ecu_config_cylinders_t config = ecu_config_global_engine.calibration.cylinders;

  memcpy((uint8_t *)&config + offset, argument, bytes);
  RETURN_IF(config.banks_count == 0u || config.banks_count > ECU_BANK_MAX, E_PARAM);
  RETURN_IF(config.cylinders_count == 0u || config.cylinders_count > ECU_CYLINDER_MAX, E_PARAM);
  for(uint32_t i = 0u; i < config.cylinders_count; i++) {
    RETURN_IF(config.setup.cylinders[i].bank >= config.banks_count, E_PARAM);
    RETURN_IF(config.setup.cylinders[i].cy_opposed >= ECU_CYLINDER_MAX, E_PARAM);
  }

  return E_OK;
}

error_t ecu_calibration_parameter_burn(ecu_calibration_parameter_t parameter)
{
  RETURN_IF((uint32_t)parameter >= ITEMSOF(pages) || pages[parameter].data == NULL, E_PARAM);

  return ecu_storage_start(ECU_STORAGE_PAGE, pages[parameter].data, pages[parameter].size);
}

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
    if(argument != NULL && parameter == ECU_CALIBRATION_PARAMETER_ENGINE) {
      err = engine_write_validate(offset, argument, bytes);
      BREAK_IF(err != E_OK);
    }

    if(page->data != NULL) {
      if(argument != NULL) {
        err = ecu_storage_copy((uint8_t *)page->data + offset, argument, bytes);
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
