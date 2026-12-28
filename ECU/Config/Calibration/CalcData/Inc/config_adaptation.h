#ifndef CONFIG_CALIBRATION_CALCDATA_INC_CONFIG_ADAPTATION_H_
#define CONFIG_CALIBRATION_CALCDATA_INC_CONFIG_ADAPTATION_H_

#include "versioned_calcdata.h"
#include "versioned_corrections.h"

typedef struct {
    uint32_t size;
    float *value;
    float *confirmation;
    time_delta_ms_t *total_time;
    time_delta_ms_t *confirmed_time;
}ecu_adaptation_view_t;

float ecu_adaptation_lookup(const ecu_config_adaptation_t *config, const ecu_adaptation_view_t *view,
    float x, float y);
error_t ecu_adaptation_get(ecu_config_corrections_t *storage, ecu_config_calibration_table_index_t index,
    ecu_adaptation_view_t *view);
error_t ecu_adaptation_reset(ecu_adaptation_view_t *view, uint32_t first, uint32_t count, bool clear_values);

#endif /* CONFIG_CALIBRATION_CALCDATA_INC_CONFIG_ADAPTATION_H_ */
