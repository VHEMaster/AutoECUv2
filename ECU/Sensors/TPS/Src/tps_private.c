/*
 * tps_private.c
 *
 *  Created on: 2 дек. 2026 г.
 *      Author: VHEMaster
 */

#include "common.h"
#include "compiler.h"
#include "tps_private.h"
#include "math_fast.h"
#include "math_misc.h"

STATIC_INLINE void tps_area_segment(float x, float *y, float *j)
{
  *y = fast_sqrt((1.0f - x) * (1.0f + x));
  *j = 0.5f * FMAF(x, *y, acosf(x));
}

static error_t tps_area_calc(const tps_geometric_area_coffs_t *coeffs,
    float position, tps_geometric_area_item_t *result)
{
  float delta, sh, ch, v;
  float g, k, h, a;
  float x0, x1, y0, y1, j0, j1;
  float area;
  tps_geometric_area_item_t value;

  RETURN_IF(coeffs == NULL || result == NULL ||
      !isfinite(position) ||
      !(coeffs->area_max > 0.0f) ||
      !(position >= 0.0f && position <= 100.0f), E_PARAM);

  a = coeffs->shaft_ratio;

  if(position == 0.0f) {
    area = 0.0f;
  } else if(position == 100.0f) {
    area = coeffs->area_max;
  } else {
    delta = coeffs->angle_range * (position * 0.005f);
    sh = sinf(delta);
    ch = cosf(delta);
    v = FMAF(coeffs->tan_closed, ch, sh);

    g = MINF(1.0f, 2.0f * sh * v);
    k = 1.0f - g;
    h = 2.0f * coeffs->plate_ratio_scaled * sh * ch;

    x0 = a;
    if(coeffs->plate_ratio > 0.0f && v > 0.0f) {
      x0 = MAXF(x0, coeffs->plate_ratio_scaled * ch / v);
    }

    if(g <= 0.0f || x0 >= 1.0f) {
      area = 0.0f;

    } else if(k + h <= a) {
      area = coeffs->area_max;

    } else {
      x1 = x0;
      if(k > 0.0f && FMAF(k, x0, h) < a) {
        x1 = CLAMPF((a - h) / k, x0, 1.0f);
      }

      tps_area_segment(x0, &y0, &j0);
      if(x1 == x0) {
        area = coeffs->area_scale * FMAF(g, j0, -h * y0);

      } else {
        tps_area_segment(x1, &y1, &j1);
        area = coeffs->area_scale * (FMAF(-a, y0 - y1, j0 - j1) +
            FMAF(g, j1, -h * y1));
      }
    }
  }

  area = CLAMPF(area, 0.0f, coeffs->area_max);
  value.geometric = area;
  value.relative = area >= coeffs->area_max ? 1.0f :
      area * coeffs->inv_area_max;

  *result = value;

  return E_OK;
}

error_t tps_area_init(tps_ctx_t *ctx, const tps_config_geometric_area_t *config)
{
  error_t err = E_OK;
  tps_geometric_area_item_t area;
  tps_geometric_area_coffs_t *c;
  float x, y, j;
  float position;

  do {

    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    ctx->geometric_area.valid = false;

    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    BREAK_IF_ACTION(!isfinite(config->body_diameter) ||
        !isfinite(config->shaft_diameter) ||
        !isfinite(config->plate_thickness) ||
        !isfinite(config->angle_closed_deg), err = E_PARAM);

    BREAK_IF_ACTION(config->body_diameter <= 0.0f ||
        !(config->shaft_diameter > 0.0f && config->shaft_diameter < config->body_diameter) ||
        !(config->plate_thickness > 0.0f && config->plate_thickness < config->body_diameter) ||
        !(config->angle_closed_deg > 0.0f && config->angle_closed_deg < 90.0f), err = E_PARAM);


    BREAK_IF_ACTION(config->position_table[0u] != 0.0f, err = E_PARAM);
    BREAK_IF_ACTION(config->position_table[TPS_POSITION_TABLE_SIZE - 1u] != 100.0f, err = E_PARAM);

    c = &ctx->geometric_area.coffs;
    c->area_scale = config->body_diameter * config->body_diameter;
    c->shaft_ratio = config->shaft_diameter / config->body_diameter;
    c->plate_ratio = config->plate_thickness / config->body_diameter;
    c->angle_closed = config->angle_closed_deg / (180.0f / (float)M_PI);
    c->angle_range = (float)M_PI_2 - c->angle_closed;

    BREAK_IF_ACTION(!(c->angle_range > 0.0f), err = E_PARAM);

    c->tan_closed = tanf(c->angle_closed);
    c->plate_ratio_scaled = c->plate_ratio / cosf(c->angle_closed);

    x = MAXF(c->shaft_ratio, c->plate_ratio);
    tps_area_segment(x, &y, &j);
    c->area_max = c->area_scale * FMAF(-x, y, j);

    BREAK_IF_ACTION(!isfinite(c->area_max) || !(c->area_max > 0.0f), err = E_BADVALUE);

    c->inv_area_max = 1.0f / c->area_max;
    BREAK_IF_ACTION(!isfinite(c->inv_area_max), err = E_OVERFLOW);

    for(uint32_t i = 0; i < TPS_POSITION_TABLE_SIZE; i++) {
      position = config->position_table[i];

      err = tps_area_calc(&ctx->geometric_area.coffs, position, &area);
      BREAK_IF(err != E_OK);

      ctx->geometric_area.area_table.values[i] = area;
    }
    BREAK_IF(err != E_OK);

    ctx->geometric_area.valid = true;

  } while(0);

  return err;
}

error_t tps_area_calculate(tps_ctx_t *ctx, float position, float *p_area_rel, float *p_area_abs)
{
  error_t err = E_OK;
  sMathInterpolateInput input;
  float area_rel, area_abs;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->geometric_area.valid != true, err = E_INVALACT);

    position = CLAMPF(position, 0.0f, 100.0f);

    input = math_interpolate_input(position,
        ctx->config.geometric_area.position_table,
        TPS_POSITION_TABLE_SIZE);

    if(p_area_rel != NULL) {
      area_rel = math_interpolate_1d_offset(&input,
          &ctx->geometric_area.area_table.values[0].relative,
          sizeof(tps_geometric_area_item_t));
      *p_area_rel = area_rel;
    }

    if(p_area_abs != NULL) {
      area_abs = math_interpolate_1d_offset(&input,
          &ctx->geometric_area.area_table.values[0].geometric,
          sizeof(tps_geometric_area_item_t));
      area_abs += ctx->config.geometric_area.closed_area;
      *p_area_abs = area_abs;
    }

  } while(0);

  return err;
}

error_t tps_position_from_area(tps_ctx_t *ctx, float geometric_area, float *p_position)
{
  error_t err = E_OK;
  sMathInterpolateInput input;
  float position;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(p_position == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->geometric_area.valid != true, err = E_INVALACT);

    geometric_area -= ctx->config.geometric_area.closed_area;
    geometric_area = CLAMPF(geometric_area, 0.0f, ctx->geometric_area.coffs.area_max);

    input = math_interpolate_input_offset(geometric_area,
        &ctx->geometric_area.area_table.values[0].geometric,
        TPS_POSITION_TABLE_SIZE, sizeof(ctx->geometric_area.area_table.values[0]));

    position = math_interpolate_1d(&input, ctx->config.geometric_area.position_table);

    *p_position = position;


  } while(0);

  return err;
}
