/*
 * tunerstudio_arbiter.h
 *
 *  Created on: Nov 26, 2026
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_ARBITER_H_
#define COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_ARBITER_H_

#include "common.h"

#define TUNERSTUDIO_BLOCK_SIZE           512u
#define TUNERSTUDIO_PAGE_HEADER          9u
#define TUNERSTUDIO_TRANSFER_LEN         (TUNERSTUDIO_PAGE_HEADER + TUNERSTUDIO_BLOCK_SIZE)
#define TUNERSTUDIO_SESSION_TIMEOUT_MS   3000u

typedef struct tunerstudio_ctx_tag tunerstudio_ctx_t;

typedef enum {
  TUNERSTUDIO_TRANSPORT_NONE = 0,
  TUNERSTUDIO_TRANSPORT_LWIP,
  TUNERSTUDIO_TRANSPORT_RS422,
  TUNERSTUDIO_TRANSPORT_VCP,
  TUNERSTUDIO_TRANSPORT_MAX
}tunerstudio_transport_t;

typedef enum {
  TUNERSTUDIO_ARBITER_IDLE = 0,
  TUNERSTUDIO_ARBITER_RX_READY,
  TUNERSTUDIO_ARBITER_PROCESSING,
  TUNERSTUDIO_ARBITER_TX_READY
}tunerstudio_arbiter_state_t;

typedef struct {
    tunerstudio_arbiter_state_t state;
    tunerstudio_transport_t owner;
    uint32_t generation;
    uint32_t last_activity;
    uint16_t length;
    uint16_t pos;
    error_t error_code;
    uint8_t payload[TUNERSTUDIO_TRANSFER_LEN];
}tunerstudio_arbiter_t;

/* Main-loop context only. Ownership persists between commands. */
void tunerstudio_arbiter_sync(tunerstudio_ctx_t *ctx);
void tunerstudio_arbiter_release(tunerstudio_ctx_t *ctx, tunerstudio_transport_t transport);
bool tunerstudio_arbiter_available(const tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport);
uint32_t tunerstudio_arbiter_input(tunerstudio_ctx_t *ctx, tunerstudio_transport_t transport,
    const void *data, uint32_t bytes);
error_t tunerstudio_arbiter_tx_peek(tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport,
    const uint8_t **payload, uint16_t *length);
error_t tunerstudio_arbiter_tx_consume(tunerstudio_arbiter_t *arbiter, tunerstudio_transport_t transport,
    uint16_t length);
void tunerstudio_arbiter_complete(tunerstudio_ctx_t *ctx, error_t err, uint16_t length);

#endif /* COMMUNICATION_TUNERSTUDIO_INC_TUNERSTUDIO_ARBITER_H_ */
