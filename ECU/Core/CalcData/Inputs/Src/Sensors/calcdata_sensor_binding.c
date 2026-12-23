/*
 * calcdata_sensor_binding.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensor_binding.h"
#include "config_global.h"

error_t calcdata_sensor_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  const ecu_core_calcdata_sensor_binding_t *sensor = builder->instance->userdata;
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_IO,
          .io = {
              .role = sensor->role,
              .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
              .read_write = ECU_COMMON_READ
          }
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  uint32_t end = sensor->slot + 1;
  error_t err = E_OK;

  do {
    if(sensor->role == CALCDATA_IO_ROLE_ECT) {
      end = ECU_CONFIG_IO_ECT_MAX;
    } else if(sensor->role == CALCDATA_IO_ROLE_IAT) {
      end = ECU_CONFIG_IO_IAT_MAX;
    }
    for(uint32_t i = sensor->slot; i < end; i++) {
      input.parameter.io.slot = i;
      input.parameter.io.parameter = sensor->parameter;
      err = calcdata_builder_input(builder, &input);
      if(err == E_NOTRDY) {
        err = E_OK;
        continue;
      }
      BREAK_IF(err != E_OK);
      input.parameter.io.parameter = sensor->trusted;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
      if(sensor->role == CALCDATA_IO_ROLE_IAT) {
        builder->instance->userdata = &ctx->calibration->calcdata.setup.iat_model.sensors[i];
        break;
      }
    }
  } while(0);

  return err;
}
