/*
 * versioned_tps.h
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#ifndef CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TPS_H_
#define CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TPS_H_

#include "common.h"
#include "time.h"
#include "config_gpio.h"

#define TPS_CONFIG_SIGNALS_MAX    (2)
#define TPS_POSITION_TABLE_SIZE    (32)

typedef enum {
  TPS_CONFIG_VERSION_V1 = 0,
  TPS_CONFIG_VERSION_MAX
}tps_config_versions_t;

typedef struct {
    float voltage_pos_min;
    float voltage_pos_max;
    float voltage_low_thr;
    float voltage_high_thr;

    ecu_gpio_input_pin_t input_pin;
}tps_config_signal_t;

typedef struct {
    float position_table[TPS_POSITION_TABLE_SIZE];
    float area_table[TPS_POSITION_TABLE_SIZE];

    float body_diameter;
    float shaft_diameter;
    float plate_thickness;
    float angle_closed_deg;
    float closed_area;
}tps_config_geometric_area_t;


typedef enum {
  TPS_CONFIG_GEOMETRIC_AREA_TYPE_DISABLED = 0,
  TPS_CONFIG_GEOMETRIC_AREA_TYPE_BY_CALCULATION,
  TPS_CONFIG_GEOMETRIC_AREA_TYPE_BY_TABLE,
  TPS_CONFIG_GEOMETRIC_AREA_TYPE_MAX,
}tps_config_geometric_area_type_t;

typedef struct {
    bool enabled;
    uint8_t signals_used_count;
    tps_config_signal_t signals[TPS_CONFIG_SIGNALS_MAX];

    float signals_position_imbalance_max;
    time_delta_us_t signals_position_imbalance_timewindow;

    float position_min;
    float position_max;
    float position_min_clamp;
    float position_max_clamp;
    float slew_rate;
    float dead_zone;

    time_delta_us_t boot_time;

    tps_config_geometric_area_type_t geometric_area_calc_type;
    tps_config_geometric_area_t geometric_area;

    uint32_t align ALIGNED_CACHE;
}tps_config_v1_t ALIGNED_CACHE;

typedef tps_config_v1_t tps_config_t;

#endif /* CONFIG_VERSIONED_SENSORS_INC_VERSIONED_TPS_H_ */
