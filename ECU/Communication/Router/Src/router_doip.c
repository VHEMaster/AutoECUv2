/*
 * router_doip.c
 *
 *  Created on: Nov 18, 2026
 *      Author: VHEMaster
 */

#include "router.h"
#include "router_private.h"
#include "config_comm.h"

static void router_doip_reset(router_diag_doip_ctx_t *diag_ctx)
{
  if(diag_ctx->state != ROUTER_DOIP_STATE_IDLE && diag_ctx->state != ROUTER_DOIP_STATE_RESET) {
    (void)doip_message_complete(diag_ctx->doip_ctx, &diag_ctx->message);
  }
  if(diag_ctx->uds_ctx != NULL) {
    (void)uds_reset(diag_ctx->uds_ctx);
  }
#ifndef BOOTLOADER
  if(diag_ctx->obd2_ctx != NULL) {
    (void)obd2_reset(diag_ctx->obd2_ctx);
  }
#endif /* BOOTLOADER */
  diag_ctx->state = ROUTER_DOIP_STATE_RESET;
  diag_ctx->response_pending = false;
}

error_t router_configure_doip(router_ctx_t *ctx, ecu_comm_doip_t instance)
{
  error_t err = E_OK;
  const router_config_doip_t *config;
  router_diag_doip_ctx_t *diag_ctx;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);

    config = &ctx->config.diagnostics.doip[instance];
    diag_ctx = &ctx->diag.doip_ctx[instance];

    if(diag_ctx->active) {
      router_doip_reset(diag_ctx);
    }

    memset(diag_ctx, 0u, sizeof(*diag_ctx));
    diag_ctx->config = config;

    BREAK_IF(config->enabled == false);
    BREAK_IF_ACTION(config->uds_instance >= ECU_COMM_UDS_MAX && config->obd2_instance >= ECU_COMM_OBD2_MAX, err = E_PARAM);

    err = ecu_comm_get_doip_ctx(instance, &diag_ctx->doip_ctx);
    BREAK_IF(err != E_OK);

    if(config->uds_instance < ECU_COMM_UDS_MAX) {
      err = ecu_comm_get_uds_ctx(config->uds_instance, &diag_ctx->uds_ctx);
      BREAK_IF(err != E_OK);
    }

#ifndef BOOTLOADER
    if(config->obd2_instance < ECU_COMM_OBD2_MAX) {
      err = ecu_comm_get_obd2_ctx(config->obd2_instance, &diag_ctx->obd2_ctx);
      BREAK_IF(err != E_OK);
    }
#endif /* BOOTLOADER */

    diag_ctx->active = true;
    diag_ctx->state = ROUTER_DOIP_STATE_RESET;

  } while(0);

  return err;
}

static void router_handle_diag_protocol_doip(router_diag_doip_ctx_t *diag_ctx)
{
  error_t err = E_OK;
  bool upstream;
  bool downstream;

  do {
    if(diag_ctx->state == ROUTER_DOIP_STATE_RESET) {
      BREAK_IF(diag_ctx->uds_ctx != NULL && diag_ctx->uds_ctx->reset_trigger);
      BREAK_IF(diag_ctx->obd2_ctx != NULL && diag_ctx->obd2_ctx->reset_trigger);
      diag_ctx->state = ROUTER_DOIP_STATE_IDLE;
    }
    if(diag_ctx->state != ROUTER_DOIP_STATE_IDLE) {
      err = doip_message_is_active(diag_ctx->doip_ctx, &diag_ctx->message);
      BREAK_IF(err == E_AGAIN);
      if(err != E_OK || time_diff(time_now_us(), diag_ctx->request_time) >= 5u * TIME_US_IN_S) {
        router_doip_reset(diag_ctx);
        break;
      }
    }
    if(diag_ctx->state == ROUTER_DOIP_STATE_IDLE) {
      diag_ctx->upstream_data_len = sizeof(diag_ctx->upstream_data);
      err = doip_data_read_upstream(diag_ctx->doip_ctx, &diag_ctx->message,
          diag_ctx->upstream_data, &diag_ctx->upstream_data_len);
      BREAK_IF(err != E_OK);

#ifndef BOOTLOADER
      diag_ctx->obd2 = diag_ctx->upstream_data[0] >= OBD2_SID_CURRENT_DATA &&
          diag_ctx->upstream_data[0] <= OBD2_SID_PERMANENT_DIAGNOSTIC_TROUBLE_CODES;
#endif /* BOOTLOADER */
      diag_ctx->state = ROUTER_DOIP_STATE_UPSTREAM;
      diag_ctx->response_pending = false;
      diag_ctx->downstream_token = 0u;
      diag_ctx->request_time = time_now_us();
    }
    if(diag_ctx->state == ROUTER_DOIP_STATE_UPSTREAM) {
#ifndef BOOTLOADER
      if(diag_ctx->obd2 && diag_ctx->obd2_ctx != NULL) {
        err = obd2_message_write_upstream(diag_ctx->obd2_ctx, diag_ctx->upstream_data, diag_ctx->upstream_data_len);
      } else
#endif /* BOOTLOADER */
      if(!diag_ctx->obd2 && diag_ctx->uds_ctx != NULL) {
        uint64_t owner = ((uint64_t)(uintptr_t)&diag_ctx->doip_ctx->connections[diag_ctx->message.connection] << 32u) |
            diag_ctx->message.generation;
        err = uds_message_write_upstream_from(diag_ctx->uds_ctx, diag_ctx->upstream_data, diag_ctx->upstream_data_len,
            owner, diag_ctx->message.target_address == diag_ctx->doip_ctx->config.logical_address);
      } else {
        err = E_NOTSUPPORT;
      }
      BREAK_IF(err == E_AGAIN);
      if(err == E_OK) {
        diag_ctx->state = ROUTER_DOIP_STATE_RESPONSE;
      } else {
        diag_ctx->downstream_data[0] = 0x7Fu;
        diag_ctx->downstream_data[1] = diag_ctx->upstream_data[0];
        diag_ctx->downstream_data[2] = err == E_OVERFLOW ? 0x13u : 0x11u;
        diag_ctx->downstream_data_len = 3u;
        diag_ctx->state = ROUTER_DOIP_STATE_DOWNSTREAM;
      }
      /* Let the protocol main loop consume the request before polling a reply. */
      break;
    }
    if(diag_ctx->state == ROUTER_DOIP_STATE_RESPONSE) {
      diag_ctx->downstream_data_len = sizeof(diag_ctx->downstream_data);
#ifndef BOOTLOADER
      if(diag_ctx->obd2) {
        upstream = diag_ctx->obd2_ctx->upstream_available;
        downstream = diag_ctx->obd2_ctx->downstream_available;
        err = obd2_message_read_downstream(diag_ctx->obd2_ctx, diag_ctx->downstream_data, &diag_ctx->downstream_data_len);
      } else
#endif /* BOOTLOADER */
      {
        upstream = diag_ctx->uds_ctx->upstream_available;
        downstream = diag_ctx->uds_ctx->downstream_available;
        err = uds_message_read_downstream_ex(diag_ctx->uds_ctx, diag_ctx->downstream_data,
            &diag_ctx->downstream_data_len, &diag_ctx->downstream_token);
      }
      if(err == E_AGAIN) {
        /* Existing protocol handlers also support requests with no response. */
        if(!upstream && !downstream && !diag_ctx->response_pending) {
          err = doip_message_complete(diag_ctx->doip_ctx, &diag_ctx->message);
          if(err != E_AGAIN) {
            diag_ctx->state = ROUTER_DOIP_STATE_IDLE;
          }
        }
        break;
      }
      if(err != E_OK) {
        router_doip_reset(diag_ctx);
        break;
      }
      diag_ctx->state = ROUTER_DOIP_STATE_DOWNSTREAM;
    }
    if(diag_ctx->state == ROUTER_DOIP_STATE_DOWNSTREAM) {
      err = doip_data_write_downstream_ex(diag_ctx->doip_ctx, &diag_ctx->message,
          diag_ctx->downstream_data, diag_ctx->downstream_data_len, diag_ctx->downstream_token);
      BREAK_IF(err == E_AGAIN);
      if(err != E_OK) {
        router_doip_reset(diag_ctx);
        break;
      }
      diag_ctx->response_pending = !diag_ctx->obd2 && diag_ctx->downstream_data_len == 3u &&
          diag_ctx->downstream_data[0] == 0x7Fu && diag_ctx->downstream_data[2] == 0x78u;
      diag_ctx->state = diag_ctx->response_pending ? ROUTER_DOIP_STATE_RESPONSE : ROUTER_DOIP_STATE_IDLE;
      diag_ctx->request_time = time_now_us();
    }

  } while(0);
}

void router_handle_doip(router_ctx_t *ctx, ecu_comm_doip_t instance)
{
  if(ctx->diag.doip_ctx[instance].active) {
    router_handle_diag_protocol_doip(&ctx->diag.doip_ctx[instance]);
  }
}
