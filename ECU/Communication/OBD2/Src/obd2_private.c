/*
 * obd2_private.c
 *
 *  Created on: Oct 30, 2025
 *      Author: VHEMaster
 */

#include "obd2.h"
#include "config_common.h"

static const uint8_t obd2_pid_type_item_length[OBD2_PID_TYPE_MAX] = {
    [OBD2_PID_TYPE_UNDEFINED] = 0,
    [OBD2_PID_TYPE_RAW_SINGLE_BYTE] = 1,
    [OBD2_PID_TYPE_RAW_SINGLE_WORD] = 2,
    [OBD2_PID_TYPE_RAW_SINGLE_DWORD] = 4,
    [OBD2_PID_TYPE_RAW_DUAL_BYTES] = 1,
    [OBD2_PID_TYPE_RAW_DUAL_WORD] = 2,
    [OBD2_PID_TYPE_RAW_QUAD_BYTES] = 1,
    [OBD2_PID_TYPE_SINGLE_BYTE] = 1,
    [OBD2_PID_TYPE_SINGLE_WORD] = 2,
    [OBD2_PID_TYPE_SINGLE_DWORD] = 4,
    [OBD2_PID_TYPE_DUAL_BYTES] = 1,
    [OBD2_PID_TYPE_DUAL_WORDS] = 2,
    [OBD2_PID_TYPE_QUAD_BYTES] = 1,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_BYTES] = 1,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_BYTES] = 1,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_SEXTUPLE_BYTES] = 1,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_WORDS] = 2,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_WORDS] = 2,
    [OBD2_PID_TYPE_SIGNED_SINGLE_WORD] = 2,
};

static const uint8_t obd2_pid_type_item_count[OBD2_PID_TYPE_MAX] = {
    [OBD2_PID_TYPE_UNDEFINED] = 0,
    [OBD2_PID_TYPE_RAW_SINGLE_BYTE] = 1,
    [OBD2_PID_TYPE_RAW_SINGLE_WORD] = 1,
    [OBD2_PID_TYPE_RAW_SINGLE_DWORD] = 1,
    [OBD2_PID_TYPE_RAW_DUAL_BYTES] = 2,
    [OBD2_PID_TYPE_RAW_DUAL_WORD] = 2,
    [OBD2_PID_TYPE_RAW_QUAD_BYTES] = 4,
    [OBD2_PID_TYPE_SINGLE_BYTE] = 1,
    [OBD2_PID_TYPE_SINGLE_WORD] = 1,
    [OBD2_PID_TYPE_SINGLE_DWORD] = 1,
    [OBD2_PID_TYPE_DUAL_BYTES] = 2,
    [OBD2_PID_TYPE_DUAL_WORDS] = 2,
    [OBD2_PID_TYPE_QUAD_BYTES] = 4,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_BYTES] = 2,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_BYTES] = 4,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_SEXTUPLE_BYTES] = 6,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_WORDS] = 2,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_WORDS] = 4,
    [OBD2_PID_TYPE_SIGNED_SINGLE_WORD] = 1,
};

static const bool obd2_pid_type_item_isfloat[OBD2_PID_TYPE_MAX] = {
    [OBD2_PID_TYPE_UNDEFINED] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_BYTE] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_WORD] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_DWORD] = false,
    [OBD2_PID_TYPE_RAW_DUAL_BYTES] = false,
    [OBD2_PID_TYPE_RAW_DUAL_WORD] = false,
    [OBD2_PID_TYPE_RAW_QUAD_BYTES] = false,
    [OBD2_PID_TYPE_SINGLE_BYTE] = true,
    [OBD2_PID_TYPE_SINGLE_WORD] = true,
    [OBD2_PID_TYPE_SINGLE_DWORD] = true,
    [OBD2_PID_TYPE_DUAL_BYTES] = true,
    [OBD2_PID_TYPE_DUAL_WORDS] = true,
    [OBD2_PID_TYPE_QUAD_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_SEXTUPLE_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_WORDS] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_WORDS] = true,
    [OBD2_PID_TYPE_SIGNED_SINGLE_WORD] = true,
};

static const bool obd2_pid_type_item_has_prefix[OBD2_PID_TYPE_MAX] = {
    [OBD2_PID_TYPE_UNDEFINED] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_BYTE] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_WORD] = false,
    [OBD2_PID_TYPE_RAW_SINGLE_DWORD] = false,
    [OBD2_PID_TYPE_RAW_DUAL_BYTES] = false,
    [OBD2_PID_TYPE_RAW_DUAL_WORD] = false,
    [OBD2_PID_TYPE_RAW_QUAD_BYTES] = false,
    [OBD2_PID_TYPE_SINGLE_BYTE] = false,
    [OBD2_PID_TYPE_SINGLE_WORD] = false,
    [OBD2_PID_TYPE_SINGLE_DWORD] = false,
    [OBD2_PID_TYPE_DUAL_BYTES] = false,
    [OBD2_PID_TYPE_DUAL_WORDS] = false,
    [OBD2_PID_TYPE_QUAD_BYTES] = false,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_SEXTUPLE_BYTES] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_DUAL_WORDS] = true,
    [OBD2_PID_TYPE_PREFIX_BYTE_PLUS_QUAD_WORDS] = true,
    [OBD2_PID_TYPE_SIGNED_SINGLE_WORD] = false,
};

static void obd2_sid_current_data(obd2_ctx_t *ctx);
static void obd2_sid_freeze_frame_data(obd2_ctx_t *ctx);
static void obd2_sid_diagnostic_trouble_codes(obd2_ctx_t *ctx);
static void obd2_sid_clear_diagnostic_information(obd2_ctx_t *ctx);
static void obd2_sid_oxygen_sensor_monitoring(obd2_ctx_t *ctx);
static void obd2_sid_on_board_monitoring_tests(obd2_ctx_t *ctx);
static void obd2_sid_pending_diagnostic_trouble_codes(obd2_ctx_t *ctx);
static void obd2_sid_vehicle_information(obd2_ctx_t *ctx);
static void obd2_sid_permament_diagnostic_trouble_codes(obd2_ctx_t *ctx);

void obd2_loop_handler(obd2_ctx_t *ctx)
{
  time_us_t now;

  do {
    now = time_now_us();

    if(ctx->reset_trigger) {
      ctx->downstream_available = false;
      ctx->upstream_available = false;
      ctx->error_code = OBD2_OK;
      ctx->reset_trigger = false;
      break;
    }

    if(!ctx->downstream_available) {
      if(ctx->upstream_available) {

        ctx->downstream_data_len = 0;
        ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_POSITIVE_OFFSET + ctx->upstream_data[0];

        switch(ctx->upstream_data[0]) {
          case OBD2_SID_CURRENT_DATA:
            obd2_sid_current_data(ctx);
            break;
          case OBD2_SID_FREEZE_FRAME_DATA:
            obd2_sid_freeze_frame_data(ctx);
            break;
          case OBD2_SID_DIAGNOSTIC_TROUBLE_CODES:
            obd2_sid_diagnostic_trouble_codes(ctx);
            break;
          case OBD2_SID_CLEAR_DIAGNOSTIC_INFORMATION:
            obd2_sid_clear_diagnostic_information(ctx);
            break;
          case OBD2_SID_OXYGEN_SENSOR_MONITORING:
            obd2_sid_oxygen_sensor_monitoring(ctx);
            break;
          case OBD2_SID_ON_BOARD_MONITORING_TESTS:
            obd2_sid_on_board_monitoring_tests(ctx);
            break;
          case OBD2_SID_PENDING_DIAGNOSTIC_TROUBLE_CODES:
            obd2_sid_pending_diagnostic_trouble_codes(ctx);
            break;
          case OBD2_SID_VEHICLE_INFORMATION:
            obd2_sid_vehicle_information(ctx);
            break;
          case OBD2_SID_PERMANENT_DIAGNOSTIC_TROUBLE_CODES:
            obd2_sid_permament_diagnostic_trouble_codes(ctx);
            break;
          default:
            ctx->downstream_data_len = 0;
            ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
            ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
            ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
            ctx->downstream_available = true;
            break;
        }

        ctx->upstream_available = false;
        ctx->downstream_time = now;
      }
    } else if(time_diff(now, ctx->downstream_time) >= OBD2_DOWNSTREAM_TIMEOUT) {
      ctx->reset_trigger = true;
      continue;
    }
  } while(0);
}

static void obd2_sid_current_data(obd2_ctx_t *ctx)
{
  error_t err = E_OK;
  uint8_t adder;
  uint32_t payload;
  uint8_t pid;

  uint8_t dlen;
  obd2_mode1_pid_type_t dtype;
  obd2_mode1_data_t *md1;
  uint8_t items_count;
  float raw;
  const obd2_config_mode_01_linkage_parameter_t *param_cfg;
  ecu_core_runtime_value_ctx_t param_value;
  bool response_too_long = false;

  do {
    for(int i = 1; i < ctx->upstream_data_len; i++) {
      pid = ctx->upstream_data[i];

      if(pid < OBD2_PID_01_MAX) {
        param_cfg = &ctx->config.mode_01_linkage.parameters[pid];
        dtype = ctx->mode1_setup[pid].type;
        dlen = obd2_pid_type_item_length[dtype];

        if(param_cfg->supported && dtype != OBD2_PID_TYPE_UNDEFINED) {
          md1 = &ctx->mode1_data[pid];
          items_count = obd2_pid_type_item_count[dtype];

          switch(pid) {
            case OBD2_PID_01_SUPPORTED_01_20:
            case OBD2_PID_01_SUPPORTED_21_40:
            case OBD2_PID_01_SUPPORTED_41_60:
            case OBD2_PID_01_SUPPORTED_61_80:
              BREAK_IF_ACTION(ctx->downstream_data_len + 1 > OBD2_DATA_LENGTH_MAX, response_too_long = true);
              ctx->downstream_data[ctx->downstream_data_len++] = pid;
              adder = pid;
              payload = 0;
              for(uint8_t p = 0, idx = adder + 1; p < 0x20; p++, idx++) {
                BREAK_IF(idx >= OBD2_PID_01_MAX);
                if(ctx->config.mode_01_linkage.parameters[idx].supported && ctx->mode1_setup[idx].type != OBD2_PID_TYPE_UNDEFINED) {
                  payload |= 1u << p;
                }
              }
              payload = __RBIT(payload);
              payload = __REV(payload);
              BREAK_IF_ACTION(ctx->downstream_data_len + dlen > OBD2_DATA_LENGTH_MAX, response_too_long = true);
              memcpy(&ctx->downstream_data[ctx->downstream_data_len], &payload, dlen);
              ctx->downstream_data_len += dlen;
              break;
            default:
              if(param_cfg->source == OBD2_CONFIG_MODE_01_LINKAGE_SOURCE_HARD) {
                // TODO: probably, implement
              } else if(param_cfg->source == OBD2_CONFIG_MODE_01_LINKAGE_SOURCE_COMMON) {
                memset(md1, 0, sizeof(*md1));
                for(int i = 0; i < items_count; i++) {
                  if(param_cfg->common_ids[i].bitfield.supported) {
                    err = ecu_config_common_get_parameter_value_by_id(param_cfg->common_ids[i], &param_value);
                    if(err == E_OK && param_value.valid) {
                      md1->prefix_byte |= 1u << i;
                      md1->value[i].flt = param_value.value;
                      md1->value[i].raw = roundf(param_value.value);
                    }
                  }
                }
              }
              if(param_cfg->source == OBD2_CONFIG_MODE_01_LINKAGE_SOURCE_COMMON &&
                  !obd2_pid_type_item_has_prefix[dtype] && md1->prefix_byte != ((1u << items_count) - 1u)) {
                break;
              }

              BREAK_IF_ACTION(ctx->downstream_data_len + 1 > OBD2_DATA_LENGTH_MAX, response_too_long = true);
              ctx->downstream_data[ctx->downstream_data_len++] = pid;

              if(obd2_pid_type_item_has_prefix[dtype]) {
                BREAK_IF_ACTION(ctx->downstream_data_len + 1 > OBD2_DATA_LENGTH_MAX, response_too_long = true);
                ctx->downstream_data[ctx->downstream_data_len++] = md1->prefix_byte;
              }
              for(int i = 0; i < obd2_pid_type_item_count[dtype]; i++) {
                if(param_cfg->source == OBD2_CONFIG_MODE_01_LINKAGE_SOURCE_COMMON && !(md1->prefix_byte & (1u << i))) {
                  md1->value[i].raw = 0;
                } else if(obd2_pid_type_item_isfloat[dtype]) {
                  raw = md1->value[i].flt;
                  raw -= ctx->mode1_setup[pid].gain_offset[i].offset;
                  raw /= ctx->mode1_setup[pid].gain_offset[i].gain;
                  md1->value[i].raw = roundf(raw);
                }

                payload = md1->value[i].raw << (32 - dlen * 8);
                payload = __REV(payload);
                BREAK_IF_ACTION(ctx->downstream_data_len + dlen > OBD2_DATA_LENGTH_MAX, response_too_long = true);
                memcpy(&ctx->downstream_data[ctx->downstream_data_len], &payload, dlen);
                ctx->downstream_data_len += dlen;
              }
              break;
          }
        }
      }
      BREAK_IF(response_too_long != false);
    }
    if(response_too_long) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_RESPONSE_TOO_LONG;
    } else if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SUBFUNCTION_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_freeze_frame_data(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_diagnostic_trouble_codes(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_clear_diagnostic_information(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_oxygen_sensor_monitoring(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_on_board_monitoring_tests(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_pending_diagnostic_trouble_codes(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_vehicle_information(obd2_ctx_t *ctx)
{
  uint8_t adder;
  uint32_t payload;
  uint8_t pid;
  uint8_t idx;
  uint8_t dlen;
  bool response_too_long = false;

  do {
    pid = ctx->upstream_data[1];
    if(ctx->upstream_data_len >= 3) {
      idx = ctx->upstream_data[2];
    } else {
      idx = 1;
    }

    if(pid < OBD2_PID_09_MAX && ctx->mode9_data[pid].supported) {
      switch(pid) {
        case OBD2_PID_09_SUPPORTED_01_20:
          dlen = 4;
          ctx->downstream_data[ctx->downstream_data_len++] = pid;
          adder = pid;
          payload = 0;
          for(uint8_t p = 0, idx = adder + 1; p < 0x20; p++, idx++) {
            BREAK_IF(idx >= OBD2_PID_09_MAX);
            if(ctx->mode9_data[idx].supported) {
              payload |= 1u << p;
            }
          }
          payload = __RBIT(payload);
          payload = __REV(payload);
          memcpy(&ctx->downstream_data[ctx->downstream_data_len], &payload, dlen);
          ctx->downstream_data_len += dlen;
          break;
        case OBD2_PID_09_VIN_MESSAGE_COUNT:
        case OBD2_PID_09_CALID_MESSAGE_COUNT:
        case OBD2_PID_09_CVN_MESSAGE_COUNT:
        case OBD2_PID_09_IUPR_MESSAGE_COUNT:
        case OBD2_PID_09_ECU_NAME_MESSAGE_COUNT:
        case OBD2_PID_09_ENGINE_SERIAL_MESSAGE_COUNT:
          ctx->downstream_data[ctx->downstream_data_len++] = pid;
          ctx->downstream_data[ctx->downstream_data_len++] = ctx->mode9_data[pid + 1].count;
          break;
        case OBD2_PID_09_VIN:
        case OBD2_PID_09_CALID:
        case OBD2_PID_09_CVN:
        case OBD2_PID_09_IUPR_SPARK:
        case OBD2_PID_09_ECU_NAME:
        case OBD2_PID_09_IUPR_COMPRESSION:
        case OBD2_PID_09_ENGINE_SERIAL:
          if(idx - 1u < ctx->mode9_data[pid].count) {
            ctx->downstream_data[ctx->downstream_data_len++] = pid;
            ctx->downstream_data[ctx->downstream_data_len++] = idx;
            dlen = ctx->mode9_data[pid].length[idx - 1u];
            BREAK_IF_ACTION(ctx->downstream_data_len + dlen > OBD2_DATA_LENGTH_MAX, response_too_long = true);
            memcpy(&ctx->downstream_data[ctx->downstream_data_len], ctx->mode9_data[pid].value[idx - 1u], dlen);
            ctx->downstream_data_len += dlen;
          } else {
            ctx->downstream_data_len = 0;
            ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
            ctx->downstream_data[ctx->downstream_data_len++] = pid;
            ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_REQUEST_OUT_OF_RANGE;
          }
          break;
        default:
          if(ctx->mode9_data[pid].count > 0) {
            ctx->downstream_data[ctx->downstream_data_len++] = pid;
            dlen = ctx->mode9_data[pid].length[0];
            BREAK_IF_ACTION(ctx->downstream_data_len + dlen > OBD2_DATA_LENGTH_MAX, response_too_long = true);
            memcpy(&ctx->downstream_data[ctx->downstream_data_len], ctx->mode9_data[pid].value[0], dlen);
            ctx->downstream_data_len += dlen;
          }
          break;
      }
    }
    if(response_too_long) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_RESPONSE_TOO_LONG;
    } else if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SUBFUNCTION_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}

static void obd2_sid_permament_diagnostic_trouble_codes(obd2_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = OBD2_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ctx->downstream_available = true;
  } while(0);
}
