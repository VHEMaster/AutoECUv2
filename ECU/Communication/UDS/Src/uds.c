/*
 * uds.c
 *
 *  Created on: Oct 23, 2025
 *      Author: VHEMaster
 */

#include "uds.h"
#include "uds_private.h"

#include "config_comm.h"
#ifndef BOOTLOADER
#include "config_global_ipc.h"
#endif /* BOOTLOADER */

static const uds_setup_did_t uds_setup_data_items[] = {
    { .did = UDS_DID_VIN, .type = UDS_DID_TYPE_STRING, },
};

static uds_did_value_t uds_data_values[ITEMSOF(uds_setup_data_items)];

error_t uds_init(uds_ctx_t *ctx, const uds_init_ctx_t *init)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(uds_ctx_t));
    memcpy(&ctx->init, init, sizeof(uds_init_ctx_t));

    ctx->data_items_count = ITEMSOF(uds_setup_data_items);
    ctx->data_setup = uds_setup_data_items;
    ctx->data_values = uds_data_values;

    ctx->initialized = true;

  } while(0);

  return err;
}

error_t uds_configure(uds_ctx_t *ctx, const uds_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized == false, err = E_INVALACT);
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    ctx->configured = false;

#ifdef BOOTLOADER
    memset(&ctx->id, 0u, sizeof(ctx->id));
    memcpy(ctx->id.vin, "00000000000000000", ECU_CONFIG_ID_VIN_LENGTH);
#else
    err = ecu_config_global_read(ECU_CONFIG_TYPE_CALIBRATION, ECU_CONFIG_CALIB_TYPE_ID, 0u, 0u, &ctx->id, sizeof(ctx->id));
    BREAK_IF_ACTION(err == E_BUSY, err = E_AGAIN);
    BREAK_IF(err != E_OK);
#endif /* BOOTLOADER */

    for(uint32_t i = 0; i < ITEMSOF(uds_setup_data_items); i++) {
      if(ctx->data_setup[i].did == UDS_DID_VIN) {
        ctx->data_values[i].supported = true;
        ctx->data_values[i].ascii = ctx->id.vin;
        break;
      }
    }

    memcpy(&ctx->config, config, sizeof(uds_config_t));

    ctx->configured = ctx->config.enabled;

  } while(0);

  return err;
}

error_t uds_data_get_error(uds_ctx_t *ctx, uds_error_code_t *code)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(code == NULL, err = E_PARAM);

    *code = ctx->error_code;

  } while(0);

  return err;
}

error_t uds_reset(uds_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);

    ATOMIC_STORE(ctx->reset_trigger, true);

  } while(0);

  return err;
}

void uds_loop(uds_ctx_t *ctx)
{
  do {
    BREAK_IF(ctx == NULL);
    BREAK_IF(ctx->configured == false);

    uds_loop_handler(ctx);

  } while(0);
}

error_t uds_message_write_upstream(uds_ctx_t *ctx, const uint8_t *payload, uint16_t length)
{
  return uds_message_write_upstream_from(ctx, payload, length, ((uint64_t)(uintptr_t)ctx << 32u) | 1u, true);
}

error_t uds_message_write_upstream_from(uds_ctx_t *ctx, const uint8_t *payload, uint16_t length,
    uint64_t owner, bool physical)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(payload == NULL || length == 0, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(length > UDS_DATA_LENGTH_MAX, err = E_OVERFLOW);
    BREAK_IF_ACTION(ATOMIC_LOAD(ctx->upstream_available) == true || ATOMIC_LOAD(ctx->downstream_available) == true, err = E_AGAIN);
#ifdef BOOTLOADER
    BREAK_IF_ACTION(ctx->programming_erase_pending, err = E_AGAIN);
#endif /* BOOTLOADER */
    BREAK_IF_ACTION(owner == 0u, err = E_PARAM);

    ctx->upstream_owner = owner;
    ctx->upstream_physical = physical;
    memcpy(ctx->upstream_data, payload, length);
    ctx->upstream_data_len = length;
    ATOMIC_STORE(ctx->upstream_available, true);

  } while(0);

  return err;
}

error_t uds_message_read_downstream(uds_ctx_t *ctx, uint8_t *payload, uint16_t *length)
{
  return uds_message_read_downstream_ex(ctx, payload, length, NULL);
}

error_t uds_message_read_downstream_ex(uds_ctx_t *ctx, uint8_t *payload, uint16_t *length, uint32_t *token)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(payload == NULL || length == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->configured == false, err = E_INVALACT);
    BREAK_IF_ACTION(ATOMIC_LOAD(ctx->downstream_available) == false, err = E_AGAIN);

    BREAK_IF_ACTION(*length < ctx->downstream_data_len, err = E_OVERFLOW);
    *length = ctx->downstream_data_len;
    memcpy(payload, ctx->downstream_data, ctx->downstream_data_len);
    if(token != NULL) {
      *token = ctx->downstream_token;
    }
    ctx->downstream_token = 0u;
    ATOMIC_STORE(ctx->downstream_available, false);

  } while(0);

  return err;
}
