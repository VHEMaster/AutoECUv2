#include "timings_fixture.h"
#include "config_pressure.h"
#include <assert.h>

timing_base_ctx_t test_base;
ignition_ctx_t test_ignition;
injection_ctx_t test_injection;
ecu_config_engine_calibration_t test_calibration;
static cybalance_ctx_t test_cybalance;
static knockwindow_ctx_t test_knockwindow;
ecu_powermoding_mode_t test_power_mode;
bool test_power_vote;
bool test_ignition_enable;
unsigned test_power_requests;
unsigned test_power_resets;
time_us_t test_power_reset_time;
static float test_position;

static error_t test_power_request(ecu_powermoding_request_t request)
{
  assert(request == POWERMODING_REQ_IGN_INHIBITED);
  test_power_vote = true;
  test_power_requests++;
  return E_OK;
}

static error_t test_power_reset(void)
{
  test_power_vote = false;
  test_power_resets++;
  test_power_reset_time = time_now_us();
  return E_OK;
}

static error_t test_power_get(ecu_powermoding_mode_t *mode)
{
  *mode = test_power_mode;
  return E_OK;
}

error_t ecu_config_gpio_output_get_id(ecu_gpio_output_pin_t pin, output_id_t *id)
{
  if(pin < 0 || pin >= OUTPUTS_CHS_MAX) {
    return E_PARAM;
  }
  *id = pin;
  return E_OK;
}

error_t ecu_config_gpio_output_write(ecu_gpio_output_pin_t pin, output_value_t value)
{
  return output_set_value(pin, value);
}

error_t ecu_config_gpio_input_get_id(ecu_gpio_input_pin_t pin, input_id_t *id)
{
  *id = pin;
  return E_OK;
}

error_t input_get_value(input_id_t channel, input_value_t *value, time_delta_us_t *timestamp)
{
  (void)channel;
  *value = 14000;
  if(timestamp != NULL) {
    *timestamp = time_now_us();
  }
  return E_OK;
}

error_t ecu_sensors_pressure_get_value(ecu_sensor_pressure_t instance, pressure_data_t *data)
{
  (void)instance;
  *data = (pressure_data_t) { .valid = false };
  return E_OK;
}

void ecu_config_set_ignition_enabled(bool enabled)
{
  test_ignition_enable = enabled;
}

error_t ecu_timings_get_base_ctx(ecu_timing_base_t instance, timing_base_ctx_t **ctx)
{
  (void)instance;
  *ctx = &test_base;
  return E_OK;
}

error_t ecu_timings_get_ignition_ctx(ecu_timing_base_t instance, ignition_ctx_t **ctx)
{
  (void)instance;
  *ctx = &test_ignition;
  return E_OK;
}

error_t ecu_timings_get_injection_ctx(ecu_timing_base_t instance, injection_ctx_t **ctx)
{
  (void)instance;
  *ctx = &test_injection;
  return E_OK;
}

error_t ecu_timings_get_cybalance_ctx(ecu_timing_base_t instance, cybalance_ctx_t **ctx)
{
  (void)instance;
  *ctx = &test_cybalance;
  return E_OK;
}

error_t ecu_timings_get_knockwindow_ctx(ecu_timing_base_t instance, knockwindow_ctx_t **ctx)
{
  (void)instance;
  *ctx = &test_knockwindow;
  return E_OK;
}

error_t ecu_timings_get_timing_enabled(ecu_timing_type_t type, ecu_timing_instance_t instance, bool *enabled)
{
  (void)instance;
  *enabled = type == ECU_TIMING_TYPE_IGNITION || type == ECU_TIMING_TYPE_INJECTION;
  return E_OK;
}

error_t ecu_timings_ignition_get_runtime_data_ptr(ecu_timing_ignition_t instance, ignition_runtime_ctx_t **runtime)
{
  (void)instance;
  return ignition_get_runtime_data_ptr(&test_ignition, runtime);
}

void cybalance_signal_update_callback(cybalance_ctx_t *ctx, const timing_base_data_t *data)
{
  (void)ctx;
  (void)data;
}

void knockwindow_signal_update_callback(knockwindow_ctx_t *ctx, const timing_base_data_t *data)
{
  (void)ctx;
  (void)data;
}

void test_timings_setup(unsigned cylinders, bool phased, bool shared_injection, bool shared_ignition)
{
  assert(cylinders > 0 && cylinders <= ECU_CYLINDER_MAX);
  test_hardware_reset(10000u, 4u);
  memset(&test_calibration, 0, sizeof(test_calibration));
  memset(&test_ignition, 0, sizeof(test_ignition));
  memset(&test_injection, 0, sizeof(test_injection));
  memset(&test_cybalance, 0, sizeof(test_cybalance));
  memset(&test_knockwindow, 0, sizeof(test_knockwindow));
  test_calibration.cylinders.banks_count = 1;
  test_calibration.cylinders.cylinders_count = cylinders;
  for(unsigned cy = 0; cy < cylinders; cy++) {
    test_calibration.cylinders.cylinders[cy].bank = ECU_BANK_1;
    test_calibration.cylinders.cylinders[cy].pos_offset = 720.0f * cy / cylinders;
    test_calibration.cylinders.cylinders[cy].cy_opposed = cylinders % 2u == 0u ?
        (cy + cylinders / 2u) % cylinders : ECU_CYLINDER_MAX;
  }
  test_power_mode = POWERMODING_MODE_RUNNING;
  test_power_vote = false;
  test_ignition_enable = false;
  test_power_requests = 0;
  test_power_resets = 0;
  test_power_reset_time = 0;

  timing_base_init_ctx_t base_init = {
    .calibration_config = &test_calibration,
    .powermoding_funcs = {
      .request = test_power_request,
      .reset = test_power_reset,
      .mode_get = test_power_get,
    },
  };
  assert(timing_base_init(&test_base, &base_init) == E_OK);
  timing_base_config_t base_config = {
    .enabled = true,
    .phased_only = phased,
  };
  assert(timing_base_configure(&test_base, &base_config) == E_OK);

  ignition_init_ctx_t ignition_init_ctx = { .calibration_config = &test_calibration };
  injection_init_ctx_t injection_init_ctx = { .calibration_config = &test_calibration };
  assert(ignition_init(&test_ignition, &ignition_init_ctx) == E_OK);
  assert(injection_init(&test_injection, &injection_init_ctx) == E_OK);

  ignition_config_t ignition_config = {
    .enabled = true,
    .signal_prepare_advance = 16.0f,
    .use_ignition_acceptance = true,
  };
  ignition_config_group_setup_t *ignition_group = &ignition_config.groups[0];
  ignition_group->enabled = true;
  ignition_group->mode = phased ? IGNITION_CONFIG_GROUP_MODE_SEQUENTIAL_ONLY :
      IGNITION_CONFIG_GROUP_MODE_SEMISEQUENTIAL_ONLY;
  ignition_group->voltage_to_saturation_time.items = 1;
  ignition_group->voltage_to_saturation_time.output[0] = 1000.0f;
  ignition_group->rpm_to_saturation_mult.items = 1;
  ignition_group->rpm_to_saturation_mult.output[0] = 1.0f;
  ignition_group->advance_slew_rate_earlier = 10000.0f;
  ignition_group->advance_slew_rate_later = 10000.0f;

  injection_config_t injection_config = {
    .enabled = true,
    .signal_prepare_advance = 16.0f,
  };
  injection_config_group_setup_t *injection_group = &injection_config.groups[0];
  injection_group->enabled = true;
  injection_group->mode = phased ? INJECTION_CONFIG_GROUP_MODE_SEQUENTIAL_ONLY :
      INJECTION_CONFIG_GROUP_MODE_SEMISEQUENTIAL_ONLY;
  injection_group->performance_static = 600.0f;
  injection_group->performance_static_units = INJECTION_CONFIG_GROUP_PERF_UNITS_G;
  injection_group->performance_fuel_mass_per_cc = 750.0f;
  injection_group->performance_static_fuel_pressure = 3.0f;
  injection_group->performance_fuelramp_nominal_pressure = 3.0f;
  injection_group->performance_static_seq_mul = 1.0f;
  injection_group->performance_static_semiseq_mul = 1.0f;
  injection_group->voltage_to_performance_dynamic.items = 1;
  injection_group->voltage_to_performance_dynamic.output[0] = 100.0f;
  injection_group->dutycycle_limit = 0.95f;
  injection_group->dutycycle_warning = 0.9f;
  injection_group->phase_slew_rate = 10000.0f;
  injection_group->phase_mode = INJECTION_CONFIG_GROUP_PHASE_MODE_ENDING;
  for(unsigned cy = 0; cy < ECU_CYLINDER_MAX; cy++) {
    ignition_group->cylinders[cy].disabled = cy >= cylinders;
    injection_group->cylinders[cy].disabled = cy >= cylinders;
    ignition_group->cylinders[cy].output_pin = (ecu_gpio_output_pin_t)(ECU_OUT_IGN1 +
        (shared_ignition ? cy % (cylinders / 2u) : cy));
    injection_group->cylinders[cy].output_pin = (ecu_gpio_output_pin_t)(ECU_OUT_PORT1_PIN9 +
        (shared_injection ? cy % (cylinders / 2u) : cy));
    injection_group->cylinders[cy].performance_dynamic_mul = 1.0f;
    injection_group->cylinders[cy].performance_static_mul = 1.0f;
  }

  assert(ignition_configure(&test_ignition, &ignition_config) == E_OK);
  assert(injection_configure(&test_injection, &injection_config) == E_OK);
  test_ignition.runtime.input_banked[0].allowed = (ecu_core_runtime_value_ctx_t) { 1.0f, true };
  test_ignition.runtime.input_banked[0].ignition_advance = (ecu_core_runtime_value_ctx_t) { 10.0f, true };
  test_injection.runtime.input_banked[0].allowed = (ecu_core_runtime_value_ctx_t) { 1.0f, true };
  test_injection.runtime.input_banked[0].injection_phase = (ecu_core_runtime_value_ctx_t) { -180.0f, true };
  test_injection.runtime.input_banked[0].injection_mass = (ecu_core_runtime_value_ctx_t) { 10.0f, true };

  test_base.data.crankshaft.mode = phased ? TIMING_CRANKSHAFT_MODE_VALID_PHASED : TIMING_CRANKSHAFT_MODE_VALID;
  test_base.data.crankshaft.valid = true;
  test_base.data.crankshaft.sensor_data.validity = CKP_DATA_VALID;
  test_base.data.crankshaft.sensor_data.period = 36000.0f;
  test_base.data.crankshaft.sensor_data.rpm = 60000000.0f / 36000.0f;
  test_base.data.crankshaft.sensor_data.us_per_degree_pulsed = 100.0f;
  test_base.data.crankshaft.sensor_data.us_per_degree_revolution = 100.0f;
  test_position = -360.0f;
  test_timings_position(test_position);
}

void test_timings_position(float position)
{
  timing_base_data_crankshaft_t *crankshaft = &test_base.data.crankshaft;
  crankshaft->sensor_data.previous = crankshaft->sensor_data.current;
  test_position = position;
  float clamped;
  timing_position_clamp(position, crankshaft->mode == TIMING_CRANKSHAFT_MODE_VALID_PHASED, &clamped);
  crankshaft->sensor_data.current.position = clamped;
  crankshaft->sensor_data.current.timestamp = time_now_us();
  crankshaft->sensor_data.current.valid = true;
  crankshaft->sensor_data.current_position = clamped;
  crankshaft->pos_phased = clamped;
  assert(timing_calculate_cylinders_positions(&test_base, true, true) == E_OK);
}

void test_timings_step(float degrees, bool call_base)
{
  test_advance_to(time_add(time_now_us(), LROUNDF(degrees * 100.0f)));
  test_timings_position(test_position + degrees);
  if(call_base) {
    timing_base_signal_update_cb(&test_base, &test_base.data, &test_base.diag);
  } else {
    ignition_signal_update_callback(&test_ignition, &test_base.data);
    injection_signal_update_callback(&test_injection, &test_base.data);
  }
  assert(test_primask == 0u);
}

void test_timings_revolutions(float degrees, bool call_base)
{
  while(degrees >= 6.0f) {
    test_timings_step(6.0f, call_base);
    degrees -= 6.0f;
  }
  if(degrees > 0) {
    test_timings_step(degrees, call_base);
  }
}

queuedpulse_output_state_t test_pin_state(ecu_gpio_output_pin_t pin)
{
  queuedpulse_output_state_t result;
  assert(timing_pulse_get_state(pin, &result) == E_OK);
  return result;
}
