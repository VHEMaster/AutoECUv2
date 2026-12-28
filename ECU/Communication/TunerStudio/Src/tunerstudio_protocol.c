/*
 * tunerstudio_protocol.c
 *
 *  Created on: Nov 27, 2026
 *      Author: VHEMaster
 */

#include "tunerstudio_protocol.h"

#define TUNERSTUDIO_SIGNATURE        "rusEFI AutoECUv2-CAL-RT1070"
#define TUNERSTUDIO_TIMEOUT_MS       1000u
#define TUNERSTUDIO_RUNTIME_HEADER   5u

static uint16_t tunerstudio_read_u16(const uint8_t *data)
{
  return (uint16_t)data[0] | ((uint16_t)data[1] << 8u);
}

void tunerstudio_protocol_reset(tunerstudio_stream_t *stream)
{
  stream->received = 0u;
  stream->discard = 0u;
}

/* Assemble one command in the shared packet. Leave subsequent bytes with the transport. */
uint16_t tunerstudio_protocol_input(tunerstudio_stream_t *stream, uint8_t *packet,
    const uint8_t *data, uint32_t *bytes)
{
  uint32_t now = HAL_GetTick();
  uint32_t pos = 0u;
  uint16_t expected;
  uint16_t count;
  uint16_t length = 0u;

  if(now - stream->last_rx >= TUNERSTUDIO_TIMEOUT_MS) {
    tunerstudio_protocol_reset(stream);
  }
  stream->last_rx = now;

  while(pos < *bytes) {
    if(stream->discard != 0u) {
      count = MIN(stream->discard, *bytes - pos);
      stream->discard -= count;
      pos += count;
      continue;
    }

    if(stream->received == 0u) {
      packet[0] = data[pos++];
      stream->received = 1u;
    }

    switch(packet[0]) {
      case 'Q':
        expected = 1u;
        break;
      case 'A':
        expected = TUNERSTUDIO_RUNTIME_HEADER;
        break;
      case 'r':
      case 'w':
        expected = TUNERSTUDIO_PAGE_HEADER;
        break;
      default:
        stream->received = 0u;
        continue;
    }

    if(stream->received < expected) {
      count = MIN((uint32_t)expected - stream->received, *bytes - pos);
      memcpy(&packet[stream->received], &data[pos], count);
      stream->received += count;
      pos += count;
      BREAK_IF(stream->received < expected);
    }

    if(packet[0] == 'w') {
      count = tunerstudio_read_u16(&packet[7]);
      if(count > TUNERSTUDIO_BLOCK_SIZE) {
        stream->discard = count;
        stream->received = 0u;
        continue;
      }
      expected += count;
      count = MIN((uint32_t)expected - stream->received, *bytes - pos);
      memcpy(&packet[stream->received], &data[pos], count);
      stream->received += count;
      pos += count;
      BREAK_IF(stream->received < expected);
    }

    length = expected;
    stream->received = 0u;
    break;
  }

  *bytes = pos;
  return length;
}

void tunerstudio_protocol_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  uint8_t *packet = arbiter->payload;
  uint16_t length = 0u;
  error_t err = E_OK;

  if(!ctx->configured || arbiter->state != TUNERSTUDIO_ARBITER_RX_READY) {
    return;
  }

  arbiter->state = TUNERSTUDIO_ARBITER_PROCESSING;
  switch(packet[0]) {
    case 'Q':
      length = sizeof(TUNERSTUDIO_SIGNATURE) - 1u;
      memcpy(packet, TUNERSTUDIO_SIGNATURE, length);
      break;
    default:
      err = E_PARAM;
      break;
  }

  tunerstudio_arbiter_complete(ctx, err, length);
}
