/*
 * calcdata_sensors.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensors.h"
#include "Sensors/calcdata_sensors_ect.h"
#include "Sensors/calcdata_sensors_iat.h"
#include "Sensors/calcdata_sensors_maf.h"
#include "Sensors/calcdata_sensors_barometric.h"

#include "Sensors/calcdata_sensor_binding.h"
#include "config_global.h"

typedef enum {
  CALCDATA_SENSORS_STEP_THROTTLE = 0,
  CALCDATA_SENSORS_STEP_BPS,
  CALCDATA_SENSORS_STEP_APS,
  CALCDATA_SENSORS_STEP_MAP,
  CALCDATA_SENSORS_STEP_TPS,
  CALCDATA_SENSORS_STEP_FPS,
  CALCDATA_SENSORS_STEP_FTS,

  CALCDATA_SENSORS_STEP_MAX
}ecu_core_calcdata_sensors_step_t;

typedef enum {
  CALCDATA_SENSOR_OUTPUT_VALUE = 0,

  CALCDATA_SENSOR_OUTPUT_MAX
}ecu_core_calcdata_sensor_output_t;

static void sensor_read(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_sensor_binding_t sensor_throttle_binding = {
    .role = CALCDATA_IO_ROLE_MAP,
    .slot = ECU_CONFIG_IO_MAP_THROTTLE,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_throttle_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_THROTTLE_PRESSURE
        }
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_bps_binding = {
    .role = CALCDATA_IO_ROLE_BPS,
    .slot = ECU_CONFIG_IO_BPS_PRIMARY,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_bps_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BPS_PRESSURE
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_aps_binding = {
    .role = CALCDATA_IO_ROLE_APS,
    .slot = ECU_CONFIG_IO_APS_ACCELERATOR,
    .parameter = ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION,
    .trusted = ECU_SENSOR_APS_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_aps_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_map_binding = {
    .role = CALCDATA_IO_ROLE_MAP,
    .slot = ECU_CONFIG_IO_MAP_MANIFOLD,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_map_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE
        }
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_tps_binding = {
    .role = CALCDATA_IO_ROLE_TPS,
    .slot = ECU_CONFIG_IO_TPS_PRIMARY,
    .parameter = ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION,
    .trusted = ECU_SENSOR_TPS_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_tps_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION
        }
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_fps_binding = {
    .role = CALCDATA_IO_ROLE_FPS,
    .slot = ECU_CONFIG_IO_FPS_PRIMARY,
    .parameter = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
    .trusted = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_fps_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_FPS_PRESSURE
        }
    },
};

static const ecu_core_calcdata_sensor_binding_t sensor_fts_binding = {
    .role = CALCDATA_IO_ROLE_FTS,
    .slot = ECU_CONFIG_IO_FTS_PRIMARY,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t sensors_fts_outputs[] = {
    [CALCDATA_SENSOR_OUTPUT_VALUE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_FTS_TEMPERATURE
        }
    },
};

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_SENSORS_STEP_THROTTLE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_throttle_binding,
        .outputs = sensors_throttle_outputs,
        .outputs_count = ITEMSOF(sensors_throttle_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_BPS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_bps_binding,
        .outputs = sensors_bps_outputs,
        .outputs_count = ITEMSOF(sensors_bps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_APS,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_aps_binding,
        .outputs = sensors_aps_outputs,
        .outputs_count = ITEMSOF(sensors_aps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_MAP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_map_binding,
        .outputs = sensors_map_outputs,
        .outputs_count = ITEMSOF(sensors_map_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_TPS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_tps_binding,
        .outputs = sensors_tps_outputs,
        .outputs_count = ITEMSOF(sensors_tps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_FPS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_fps_binding,
        .outputs = sensors_fps_outputs,
        .outputs_count = ITEMSOF(sensors_fps_outputs),
    },
    {
        .id = CALCDATA_SENSORS_STEP_FTS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = sensor_read,
        .configure = calcdata_sensor_configure,
        .userdata = &sensor_fts_binding,
        .outputs = sensors_fts_outputs,
        .outputs_count = ITEMSOF(sensors_fts_outputs),
    },
};

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_SENSORS_CHILD_ECT] = calcdata_sensors_ect_get_node,
    [CALCDATA_SENSORS_CHILD_IAT] = calcdata_sensors_iat_get_node,
    [CALCDATA_SENSORS_CHILD_MAF] = calcdata_sensors_maf_get_node,
    [CALCDATA_SENSORS_CHILD_BAROMETRIC] = calcdata_sensors_barometric_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_SENSORS,
    .steps = steps,
    .steps_count = ITEMSOF(steps),
    .children = children,
    .children_count = ITEMSOF(children)
};

static void sensor_read(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  calcdata_step_publish(ctx, step, CALCDATA_SENSOR_OUTPUT_VALUE, calcdata_sensor_value(step, CALCDATA_SENSOR_INPUT_VALUE));
}

error_t calcdata_sensors_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
