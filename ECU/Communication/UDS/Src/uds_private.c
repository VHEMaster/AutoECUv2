/*
 * uds_private.c
 *
 *  Created on: Nov 2, 2025
 *      Author: VHEMaster
 */

#include "uds_private.h"
#include "uds.h"
#ifdef BOOTLOADER
#include "uds_programming.h"
#endif /* BOOTLOADER */

#define UDS_SESSION_P2_TIMEOUT_MS             50u
#define UDS_SESSION_P2_STAR_TIMEOUT_10MS      500u
#define UDS_SESSION_S3_TIMEOUT                (5000u * TIME_US_IN_MS)

typedef struct {
    time_us_t last_request_time;
    uds_session_prepare_t prepare;
    uds_session_transition_t transition;
    uint64_t transition_owner;
    uint32_t transition_token;
    uint32_t next_token;
    uint32_t transmitted_token;
    uds_session_type_t transition_session;
    time_us_t transition_time;
}uds_session_ctx_t;

static uds_session_ctx_t uds_session_ctx;

static const bool uds_did_type_item_isfloat[UDS_DID_TYPE_MAX] = {
    [UDS_DID_TYPE_UNDEFINED] = false,
    [UDS_DID_TYPE_STRING] = false,
    [UDS_DID_TYPE_FLOAT] = true,
    [UDS_DID_TYPE_DWORD] = true,
    [UDS_DID_TYPE_WORD] = true,
    [UDS_DID_TYPE_BYTE] = true,
    [UDS_DID_TYPE_RAW_DWORD] = false,
    [UDS_DID_TYPE_RAW_WORD] = false,
    [UDS_DID_TYPE_RAW_BYTE] = false,
    [UDS_DID_TYPE_RAW_BOOL] = false,
};

static const uint8_t uds_did_type_item_length[UDS_DID_TYPE_MAX] = {
    [UDS_DID_TYPE_UNDEFINED] = 0,
    [UDS_DID_TYPE_STRING] = 0,
    [UDS_DID_TYPE_FLOAT] = 4,
    [UDS_DID_TYPE_DWORD] = 4,
    [UDS_DID_TYPE_WORD] = 2,
    [UDS_DID_TYPE_BYTE] = 1,
    [UDS_DID_TYPE_RAW_DWORD] = 4,
    [UDS_DID_TYPE_RAW_WORD] = 2,
    [UDS_DID_TYPE_RAW_BYTE] = 1,
    [UDS_DID_TYPE_RAW_BOOL] = 1,
};

static void uds_sid_diagnostic_session_control(uds_ctx_t *ctx);
static void uds_sid_read_dtc_information(uds_ctx_t *ctx);
static void uds_sid_read_data_by_identifier(uds_ctx_t *ctx);
#ifndef BOOTLOADER
static void uds_sid_read_memory_by_address(uds_ctx_t *ctx);
#endif /* BOOTLOADER */
static void uds_sid_tester_present(uds_ctx_t *ctx);
#ifdef BOOTLOADER
static void uds_sid_programming(uds_ctx_t *ctx);
static void uds_programming_erase_pending(uds_ctx_t *ctx, time_us_t now);
#endif /* BOOTLOADER */

static void uds_response_negative(uds_ctx_t *ctx, uds_response_code_t code)
{
  ctx->downstream_data_len = 0;
  ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_NEGATIVE_CODE;
  ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
  ctx->downstream_data[ctx->downstream_data_len++] = code;
  ATOMIC_STORE(ctx->downstream_available, true);
}

error_t uds_session_register_transition(uds_session_prepare_t prepare, uds_session_transition_t transition)
{
  if(prepare == NULL || transition == NULL) {
    return E_PARAM;
  }
  if(uds_session_ctx.transition_owner != 0u) {
    return E_BUSY;
  }
  uds_session_ctx.prepare = prepare;
  uds_session_ctx.transition = transition;
  return E_OK;
}

void uds_session_response_transmitted(uint32_t token)
{
  if(token != 0u && token == ATOMIC_LOAD(uds_session_ctx.transition_token)) {
    ATOMIC_STORE(uds_session_ctx.transmitted_token, token);
  }
}

static void uds_session_loop(void)
{
  uint32_t token = ATOMIC_EXCHANGE_ACQUIRE(uds_session_ctx.transmitted_token, 0u);

  if(token != 0u && uds_session_ctx.transition_owner != 0u &&
      token == ATOMIC_LOAD(uds_session_ctx.transition_token)) {
    uds_session_ctx.transition_owner = 0u;
    ATOMIC_STORE(uds_session_ctx.transition_token, 0u);
    uds_session_set(uds_session_ctx.transition_session);
    uds_session_ctx.transition(uds_session_ctx.transition_session);
  }
  if(uds_session_ctx.transition_owner != 0u &&
      time_diff(time_now_us(), uds_session_ctx.transition_time) >= UDS_SESSION_S3_TIMEOUT) {
    uds_session_ctx.transition_owner = 0u;
    ATOMIC_STORE(uds_session_ctx.transition_token, 0u);
  }
  if(uds_session_get() == UDS_SESSION_EXTENDED_DIAGNOSTIC &&
      time_diff(time_now_us(), uds_session_ctx.last_request_time) >= UDS_SESSION_S3_TIMEOUT) {
    uds_session_set(UDS_SESSION_DEFAULT);
  }
}

void uds_loop_handler(uds_ctx_t *ctx)
{
  time_us_t now;

  do {
    now = time_now_us();
    uds_session_loop();
#ifdef BOOTLOADER
    uds_programming_loop();
#endif /* BOOTLOADER */

    if(ATOMIC_LOAD(ctx->reset_trigger)) {
      ATOMIC_STORE(ctx->downstream_available, false);
      ctx->downstream_token = 0u;
      ATOMIC_STORE(ctx->upstream_available, false);
      ctx->error_code = UDS_OK;
      ATOMIC_STORE(ctx->reset_trigger, false);
#ifdef BOOTLOADER
      ctx->programming_erase_pending = false;
#endif /* BOOTLOADER */
      break;
    }

    if(!ATOMIC_LOAD(ctx->downstream_available)) {
#ifdef BOOTLOADER
      if(ctx->programming_erase_pending) {
        uds_programming_erase_pending(ctx, now);
        break;
      }
#endif /* BOOTLOADER */
      if(ATOMIC_LOAD(ctx->upstream_available)) {
        uds_session_ctx.last_request_time = now;

        ctx->downstream_token = 0u;
        ctx->downstream_data_len = 0;
        ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_POSITIVE_OFFSET + ctx->upstream_data[0];

        switch(ctx->upstream_data[0]) {
          case UDS_SID_DIAGNOSTIC_SESSION_CONTROL:
            uds_sid_diagnostic_session_control(ctx);
            break;
          case UDS_SID_READ_DTC_INFORMATION:
            uds_sid_read_dtc_information(ctx);
            break;
          case UDS_SID_READ_DATA_BY_IDENTIFIER:
            uds_sid_read_data_by_identifier(ctx);
            break;
#ifdef BOOTLOADER
          case UDS_SID_ROUTINE_CONTROL:
          case UDS_SID_REQUEST_DOWNLOAD:
          case UDS_SID_TRANSFER_DATA:
          case UDS_SID_REQUEST_TRANSFER_EXIT:
          case UDS_SID_READ_MEMORY_BY_ADDRESS:
          case UDS_SID_WRITE_MEMORY_BY_ADDRESS:
            uds_sid_programming(ctx);
            break;
#else
          case UDS_SID_READ_MEMORY_BY_ADDRESS:
            uds_sid_read_memory_by_address(ctx);
            break;
#endif /* BOOTLOADER */
          case UDS_SID_TESTER_PRESENT:
            uds_sid_tester_present(ctx);
            break;
          default:
            ctx->downstream_data_len = 0;
            ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_NEGATIVE_CODE;
            ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
            ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_SERVICE_NOT_SUPPORTED;
            ATOMIC_STORE(ctx->downstream_available, true);
            break;
        }

        ATOMIC_STORE(ctx->upstream_available, false);
        ctx->downstream_time = now;
      }
    } else if(time_diff(now, ctx->downstream_time) >= UDS_DOWNSTREAM_TIMEOUT) {
      ATOMIC_STORE(ctx->reset_trigger, true);
      continue;
    }
  } while(0);
}

static void uds_sid_diagnostic_session_control(uds_ctx_t *ctx)
{
  uint8_t subfunction;
  bool transition = false;
#ifdef BOOTLOADER
  uds_response_code_t code;
#endif /* BOOTLOADER */

  do {
    if(ctx->upstream_data_len != 2u) {
      uds_response_negative(ctx, UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
      break;
    }

    subfunction = ctx->upstream_data[1] & 0x7Fu;

    if(uds_session_ctx.transition_owner != 0u) {
      uds_response_negative(ctx, UDS_RESPONSE_BUSY_REPEAT_REQUEST);
      break;
    }

    switch(subfunction) {
#ifdef BOOTLOADER
      case UDS_SESSION_PROGRAMMING:
        if(!ctx->upstream_physical) {
          uds_response_negative(ctx, UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        }
        break;
      case UDS_SESSION_DEFAULT:
        transition = true;
        break;
      case UDS_SESSION_EXTENDED_DIAGNOSTIC:
        uds_response_negative(ctx, UDS_RESPONSE_SUBFUNCTION_NOT_SUPPORTED_IN_ACTIVE_SESSION);
        break;
#else
      case UDS_SESSION_PROGRAMMING:
        transition = true;
        break;
      case UDS_SESSION_DEFAULT:
      case UDS_SESSION_EXTENDED_DIAGNOSTIC:
        uds_session_set((uds_session_type_t)subfunction);
        break;
#endif /* BOOTLOADER */
      default:
        uds_response_negative(ctx, UDS_RESPONSE_SUBFUNCTION_NOT_SUPPORTED);
        break;
    }
    BREAK_IF(ATOMIC_LOAD(ctx->downstream_available));

    if(transition) {
      if(!ctx->upstream_physical || (ctx->upstream_data[1] & 0x80u) ||
          uds_session_ctx.prepare == NULL || uds_session_ctx.transition == NULL ||
          uds_session_ctx.prepare((uds_session_type_t)subfunction) != E_OK) {
        uds_response_negative(ctx, UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
        break;
      }
#ifdef BOOTLOADER
      code = uds_programming_complete(ctx->upstream_owner);
      if(code != UDS_RESPONSE_OK) {
        uds_response_negative(ctx, code);
        break;
      }
#endif /* BOOTLOADER */
      uds_session_ctx.transition_session = (uds_session_type_t)subfunction;
      uds_session_ctx.transition_owner = ctx->upstream_owner;
      uds_session_ctx.transition_time = time_now_us();
      if(++uds_session_ctx.next_token == 0u) {
        uds_session_ctx.next_token++;
      }
      ATOMIC_STORE(uds_session_ctx.transition_token, uds_session_ctx.next_token);
      ctx->downstream_token = uds_session_ctx.next_token;
    }

    if(ctx->upstream_data[1] & 0x80u) {
      ctx->downstream_data_len = 0;
    } else {
      ctx->downstream_data[ctx->downstream_data_len++] = subfunction;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_SESSION_P2_TIMEOUT_MS >> 8u;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_SESSION_P2_TIMEOUT_MS & 0xFFu;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_SESSION_P2_STAR_TIMEOUT_10MS >> 8u;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_SESSION_P2_STAR_TIMEOUT_10MS & 0xFFu;
      ATOMIC_STORE(ctx->downstream_available, true);
    }
  } while(0);
}

static void uds_sid_tester_present(uds_ctx_t *ctx)
{
  do {
    if(ctx->upstream_data_len != 2u) {
      uds_response_negative(ctx, UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
      break;
    }
    if(ctx->upstream_data[1] & 0x7Fu) {
      uds_response_negative(ctx, UDS_RESPONSE_SUBFUNCTION_NOT_SUPPORTED);
      break;
    }

#ifdef BOOTLOADER
    if(ctx->upstream_physical) {
      uds_programming_touch(ctx->upstream_owner);
    }
#endif /* BOOTLOADER */
    if(ctx->upstream_data[1] & 0x80u) {
      ctx->downstream_data_len = 0;
    } else {
      ctx->downstream_data[ctx->downstream_data_len++] = 0u;
      ATOMIC_STORE(ctx->downstream_available, true);
    }
  } while(0);
}

static void uds_sid_read_dtc_information(uds_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ATOMIC_STORE(ctx->downstream_available, true);
  } while(0);
}

static void uds_sid_read_data_by_identifier(uds_ctx_t *ctx)
{
  uint32_t payload;
  uint16_t did;
  uint16_t did_rev;

  uint8_t dlen;
  uds_did_type_t dtype;
  const uds_setup_did_t *setup = NULL;
  uds_did_value_t *value = NULL;
  float raw;

  do {
    if(ctx->upstream_data_len != 3u) {
      uds_response_negative(ctx, UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
      break;
    }

    memcpy(&did_rev, &ctx->upstream_data[1], sizeof(did_rev));
    did = __REV16(did_rev);

    if(did == UDS_DID_ACTIVE_DIAGNOSTIC_SESSION) {
      memcpy(&ctx->downstream_data[ctx->downstream_data_len], &did_rev, sizeof(did_rev));
      ctx->downstream_data_len += sizeof(did_rev);
      ctx->downstream_data[ctx->downstream_data_len++] = uds_session_get();
      ATOMIC_STORE(ctx->downstream_available, true);
      break;
    }

    for(uint32_t i = 0; i < ctx->data_items_count; i++) {
      if(ctx->data_setup[i].did == did) {
        setup = &ctx->data_setup[i];
        value = &ctx->data_values[i];
        break;
      }
    }

    if(setup != NULL && value != NULL) {
      dtype = setup->type;
      dlen = uds_did_type_item_length[dtype];

      if(value->supported && dtype != UDS_DID_TYPE_UNDEFINED) {
        switch(did) {
          default:
            memcpy(&ctx->downstream_data[ctx->downstream_data_len], &did_rev, sizeof(did_rev));
            ctx->downstream_data_len += sizeof(did_rev);

            if(dtype == UDS_DID_TYPE_FLOAT) {
              memcpy(&value->raw, &value->flt, sizeof(float));
            } else if(uds_did_type_item_isfloat[dtype]) {
              raw = value->flt;
              raw -= setup->gain_offset.offset;
              raw /= setup->gain_offset.gain;
              value->raw = roundf(raw);
            }

            payload = value->raw << (32 - dlen * 8);
            payload = __REV(payload);
            memcpy(&ctx->downstream_data[ctx->downstream_data_len], &payload, dlen);
            ctx->downstream_data_len += dlen;
            break;
        }
      }
    }
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_REQUEST_OUT_OF_RANGE;
    }
    ATOMIC_STORE(ctx->downstream_available, true);
  } while(0);
}

#ifndef BOOTLOADER
static void uds_sid_read_memory_by_address(uds_ctx_t *ctx)
{
  do {
    if(ctx->downstream_data_len <= 1) {
      ctx->downstream_data_len = 0;
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_NEGATIVE_CODE;
      ctx->downstream_data[ctx->downstream_data_len++] = ctx->upstream_data[0];
      ctx->downstream_data[ctx->downstream_data_len++] = UDS_RESPONSE_SERVICE_NOT_SUPPORTED;
    }
    ATOMIC_STORE(ctx->downstream_available, true);
  } while(0);
}
#else /* BOOTLOADER */
static void uds_sid_programming(uds_ctx_t *ctx)
{
  uds_response_code_t code;
  uint16_t length = sizeof(ctx->downstream_data);

  do {
    if(!ctx->upstream_physical) {
      uds_response_negative(ctx, UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
      break;
    }
    if(uds_session_get() != UDS_SESSION_PROGRAMMING) {
      uds_response_negative(ctx, UDS_RESPONSE_SERVICE_NOT_SUPPORTED_IN_ACTIVE_SESSION);
      break;
    }

    code = uds_programming_request(ctx->upstream_owner, ctx->upstream_data,
        ctx->upstream_data_len, ctx->downstream_data, &length);
    if(code == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING) {
      ctx->programming_erase_pending = true;
      ctx->programming_pending_time = time_now_us();
    }
    if(code != UDS_RESPONSE_OK) {
      uds_response_negative(ctx, code);
    } else {
      ctx->downstream_data_len = length;
      ATOMIC_STORE(ctx->downstream_available, true);
    }

  } while(0);
}

static void uds_programming_erase_pending(uds_ctx_t *ctx, time_us_t now)
{
  uds_response_code_t code = uds_programming_erase_result(ctx->upstream_owner);

  if(code == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING) {
    if(time_diff(now, ctx->programming_pending_time) >= 500u * TIME_US_IN_MS) {
      uds_response_negative(ctx, code);
      ctx->programming_pending_time = now;
      ctx->downstream_time = now;
    }
  } else {
    ctx->programming_erase_pending = false;
    ctx->downstream_time = now;
    if(code == UDS_RESPONSE_OK) {
      ctx->downstream_data[0] = UDS_SID_ROUTINE_CONTROL + UDS_RESPONSE_POSITIVE_OFFSET;
      ctx->downstream_data[1] = 1u;
      ctx->downstream_data[2] = ctx->upstream_data[2];
      ctx->downstream_data[3] = ctx->upstream_data[3];
      ctx->downstream_data_len = 4u;
      ATOMIC_STORE(ctx->downstream_available, true);
    } else {
      uds_response_negative(ctx, code);
    }
  }
}
#endif /* BOOTLOADER */
