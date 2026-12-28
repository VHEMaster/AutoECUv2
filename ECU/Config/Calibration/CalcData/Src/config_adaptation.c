#include "interpolation.h"
#include "config_adaptation.h"

#define ADAPTATION_VIEW(table, dimension) (ecu_adaptation_view_t){ \
    .size = dimension, \
    .value = (table).value, \
    .confirmation = (table).confirmation, \
    .total_time = (table).total_time, \
    .confirmed_time = (table).confirmed_time, \
}

error_t ecu_adaptation_get(ecu_config_corrections_t *storage, ecu_config_calibration_table_index_t index,
    ecu_adaptation_view_t *view)
{
  error_t err = E_OK;
  uint32_t slot = index;

  do {
    BREAK_IF_ACTION(storage == NULL || view == NULL || slot >= ECU_CONFIG_CALIBRATION_TABLE_MAX, err = E_PARAM);
    if(slot < ITEMSOF(storage->tables_32)) {
      *view = ADAPTATION_VIEW(storage->tables_32[slot], 32u);
      break;
    }
    slot -= ITEMSOF(storage->tables_32);
    if(slot < ITEMSOF(storage->tables_16)) {
      *view = ADAPTATION_VIEW(storage->tables_16[slot], 16u);
      break;
    }
    slot -= ITEMSOF(storage->tables_16);
    BREAK_IF_ACTION(slot >= ITEMSOF(storage->tables_8), err = E_PARAM);
    *view = ADAPTATION_VIEW(storage->tables_8[slot], 8u);
  } while(0);

  return err;
}

error_t ecu_adaptation_reset(ecu_adaptation_view_t *view, uint32_t first, uint32_t count, bool clear_values)
{
  uint32_t cells;

  RETURN_IF(view == NULL, E_PARAM);
  cells = view->size * view->size;
  RETURN_IF(first >= cells || count > cells - first, E_PARAM);
  if(clear_values) {
    memset(view->value + first, 0, count * sizeof(*view->value));
  }
  memset(view->confirmation + first, 0, count * sizeof(*view->confirmation));
  memset(view->total_time + first, 0, count * sizeof(*view->total_time));
  memset(view->confirmed_time + first, 0, count * sizeof(*view->confirmed_time));

  return E_OK;
}

float ecu_adaptation_lookup(const ecu_config_adaptation_t *config, const ecu_adaptation_view_t *view,
    float x, float y)
{
  uint32_t size = view->size;
  sMathInterpolateInput ix = math_interpolate_input(x, config->axis_x, size);
  sMathInterpolateInput iy = math_interpolate_input(y, config->axis_y, size);

  return math_interpolate_2d_limit(&ix, &iy, size, (const float (*)[size])view->value);
}
