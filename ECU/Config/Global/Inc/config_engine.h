/*
 * config_engine.h
 *
 *  Created on: May 3, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_GLOBAL_INC_CONFIG_ENGINE_H_
#define CONFIG_GLOBAL_INC_CONFIG_ENGINE_H_

#ifdef CORE_CM7
#include "versioned_calibration.h"
#include "versioned_runtime.h"
#include "versioned_devices.h"
#include "versioned_modules.h"
#include "versioned_timings.h"
#include "versioned_pressure.h"
#include "versioned_temperature.h"
#include "config_sensors_types.h"
#endif /* CORE_CM7 */

#include "versioned_comm.h"

#ifdef CORE_CM7

typedef struct {
    l9966_config_t flexio[ECU_DEVICE_FLEXIO_MAX];
    l9960_config_t motor[ECU_DEVICE_MOTOR_MAX];
    tle4729_config_t stepper[ECU_DEVICE_STEPPER_MAX];
    cj125_config_t wbo2[ECU_DEVICE_WBO2_MAX];
    max31855_config_t tcs[ECU_DEVICE_TCS_MAX];
}ecu_config_engine_devs_t;

typedef struct {
    ckp_config_t ckp[ECU_SENSOR_CKP_MAX];
    cmp_config_t cmp[ECU_SENSOR_CMP_MAX];
    egt_config_t egt[ECU_SENSOR_EGT_MAX];
    maf_config_t maf[ECU_SENSOR_MAF_MAX];
    tps_config_t tps[ECU_SENSOR_TPS_MAX];
    vss_config_t vss[ECU_SENSOR_VSS_MAX];
    aps_config_t aps[ECU_SENSOR_APS_MAX];
    pressure_config_t pressure[ECU_SENSOR_PRESSURE_MAX];
    temperature_config_t temperature[ECU_SENSOR_TEMPERATURE_MAX];
}ecu_config_engine_sens_t;

typedef struct {
    etc_config_t etc[ECU_MODULE_ETC_MAX];
    vvt_config_t vvt[ECU_MODULE_VVT_MAX];
    coolingfan_config_t coolingfan[ECU_MODULE_COOLINGFAN_MAX];
    ignpower_config_t ignpower[ECU_MODULE_IGNPOWER_MAX];
    wgcv_config_t wgcv[ECU_MODULE_WGCV_MAX];
    general_input_config_t general_input[ECU_MODULE_GENERAL_INPUT_MAX];
    general_output_config_t general_output[ECU_MODULE_GENERAL_OUTPUT_MAX];
}ecu_config_engine_modules_t;

typedef struct {
    timing_base_config_t base[ECU_TIMING_BASE_MAX];
    ignition_config_t ignition[ECU_TIMING_IGNITION_MAX];
    injection_config_t injection[ECU_TIMING_INJECTION_MAX];
    cybalance_config_t cybalance[ECU_TIMING_CYBALANCE_MAX];
    knockwindow_config_t knockwindow[ECU_TIMING_KNOCKWINDOW_MAX];
}ecu_config_engine_timings_t;

typedef struct {
    uint32_t save_adaptations_on_shutdown;
    uint32_t save_configuration_on_shutdown;
    uint32_t save_applied_calibrations_on_shutdown;
    uint32_t reserved[5];
}ecu_config_storage_t ALIGNED_CACHE;

typedef struct {
    ecu_config_data_identification_t id;
    ecu_config_io_t io;
    ecu_config_powermoding_t powermoding;
    ecu_config_cylinders_t cylinders;
    ecu_config_calcdata_t calcdata;
    ecu_config_storage_t storage;
    ecu_config_tables_t tables;

}ecu_config_engine_calibration_t;

typedef struct {
    ecu_config_corrections_t corrections;

}ecu_config_engine_runtime_t;

typedef struct {
    router_config_t router[ECU_COMM_ROUTER_MAX];
    can_config_t can[ECU_COMM_CAN_MAX];
    kwp_config_t kwp[ECU_COMM_KWP_MAX];
    isotp_config_t isotp[ECU_COMM_ISOTP_MAX];
    uds_config_t uds[ECU_COMM_UDS_MAX];
    obd2_config_t obd2[ECU_COMM_OBD2_MAX];
    signals_config_t signals[ECU_COMM_SIGNALS_MAX];
    rs422_config_t rs422[ECU_COMM_RS422_MAX];
    lwipdrv_config_t lwipdrv[ECU_COMM_LWIPDRV_MAX];
    doip_config_t doip[ECU_COMM_DOIP_MAX];
    usb_config_t usb[ECU_COMM_USB_MAX];
    tunerstudio_config_t tunerstudio[ECU_COMM_TUNERSTUDIO_MAX];

}ecu_config_engine_comm_t;

typedef struct {
    ecu_config_engine_devs_t devs;
    ecu_config_engine_sens_t sens;
    ecu_config_engine_modules_t modules;
    ecu_config_engine_timings_t timings;
    ecu_config_engine_calibration_t calibration;
    ecu_config_engine_runtime_t runtime;
    ecu_config_engine_comm_t comm;
}ecu_config_global_engine_t;

typedef struct {
    ecu_config_engine_runtime_t runtime;
}ecu_config_global_engine_double_t;

error_t ecu_config_global_get_global_engine_config(const ecu_config_global_engine_t **config);
error_t ecu_config_global_get_engine_calibration_config(const ecu_config_engine_calibration_t **config);
error_t ecu_config_global_get_engine_runtime_config(ecu_config_engine_runtime_t **config);
#endif /* CORE_CM7 */

#endif /* CONFIG_GLOBAL_INC_CONFIG_ENGINE_H_ */
