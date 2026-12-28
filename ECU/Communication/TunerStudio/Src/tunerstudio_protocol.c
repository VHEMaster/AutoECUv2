/*
 * tunerstudio_protocol.c
 *
 *  Created on: Nov 27, 2026
 *      Author: VHEMaster
 */

#include "tunerstudio_protocol.h"
#include "calibration_memory.h"
#include "config_common.h"

#define TUNERSTUDIO_SIGNATURE        "rusEFI AutoECUv2-CAL-RT1070-ADAPT"
#define TUNERSTUDIO_TIMEOUT_MS       1000u
#define TUNERSTUDIO_RUNTIME_HEADER   5u
#define TUNERSTUDIO_PARAMETER_BASE   0x40000000u
#define TUNERSTUDIO_INDEX_PAGE       0x50000000u
#define TUNERSTUDIO_INDEX_COUNT      256u
#define TUNERSTUDIO_IO_OFFSET        offsetof(tunerstudio_runtime_t, io_valid)
#define TUNERSTUDIO_RUNTIME_BYTES    (TUNERSTUDIO_IO_OFFSET + TUNERSTUDIO_IO_SLOTS * sizeof(float) + sizeof(((tunerstudio_runtime_t *)0)->io_valid))

STATIC_ASSERT(TUNERSTUDIO_IO_OFFSET == 3524u, "TunerStudio IO offset");
STATIC_ASSERT(TUNERSTUDIO_RUNTIME_BYTES == 4420u, "TunerStudio runtime layout");
STATIC_ASSERT(TUNERSTUDIO_BLOCK_SIZE <= ECU_CALIBRATION_MEMORY_BYTES_MAX, "TunerStudio block exceeds calibration RPC");
STATIC_ASSERT(ECU_CALIBRATION_MEMORY_BYTES_MAX % sizeof(float) == 0u, "Calibration RPC cell alignment");

static uint16_t tunerstudio_read_u16(const uint8_t *data)
{
  return (uint16_t)data[0] | ((uint16_t)data[1] << 8u);
}

void tunerstudio_protocol_reset(tunerstudio_stream_t *stream)
{
  stream->received = 0u;
  stream->discard = 0u;
  stream->runtime_next = 0u;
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

/* One contiguous READ + WRITE range per role/scope/slot in the FINAL snapshot. */
static error_t tunerstudio_io_collect(tunerstudio_runtime_t *runtime)
{
  const ecu_config_common_io_role_t *role;
  tunerstudio_io_binding_t *binding;
  ecu_config_parameter_id_t id = {0};
  ecu_runtime_param_index_t count;
  uint32_t params;
  uint32_t first;
  uint32_t first_scope;
  uint32_t ranges = 0u;
  uint32_t slot = 0u;
  uint32_t instance;
  error_t err;

  runtime->reserved = 0u;
  memset(runtime->io_valid, 0, sizeof(runtime->io_valid));
  for(ecu_core_calcdata_io_role_t r = 0; r < CALCDATA_IO_ROLE_MAX; r++) {
    role = ecu_config_common_get_io_role(r);
    RETURN_IF(role == NULL || role->slots == 0u, E_NOTRDY);
    RETURN_IF(role->scopes > ECU_COMMON_IO_SCOPE_MAX || role->slots > ECU_COMMON_IO_SLOTS_MAX, E_PARAM);

    id.bitfield.entity = role->entity;
    id.bitfield.type = role->type;
    params = 0u;
    for(ecu_config_common_read_write_t rw = 0; rw < ECU_COMMON_READ_WRITE_MAX; rw++) {
      err = ecu_config_common_get_entity_type_params_count(role->entity, role->type, rw, &count);
      RETURN_IF(err != E_OK, err);
      RETURN_IF(count > TUNERSTUDIO_IO_SLOTS - params, E_PARAM);
      if(params == 0u) {
        id.bitfield.read_write = rw;
      }
      params += count;
    }

    /* Bank bindings already include the shared assignment when present. */
    first_scope = role->scopes > 1u ? ECU_COMMON_IO_BANK_1 : ECU_COMMON_IO_SHARED;
    for(uint32_t scope = first_scope; scope < role->scopes; scope++) {
      for(uint32_t i = 0; i < role->slots; i++) {
        RETURN_IF(ranges >= TUNERSTUDIO_IO_BINDINGS || params > TUNERSTUDIO_IO_SLOTS - slot, E_PARAM);
        binding = &runtime->io[ranges++];
        binding->first = UINT16_MAX;
        binding->count = params;
        instance = role->instance[scope][i];
        if(instance != ECU_ENTITY_NONE) {
          id.bitfield.instance = instance;
          err = ecu_config_common_get_parameter_index_by_id(id, &first);
          RETURN_IF(err != E_OK, err);
          RETURN_IF(first > TUNERSTUDIO_RUNTIME_SLOTS - params, E_PARAM);
          binding->first = first;
          for(uint32_t j = 0; j < params; j++) {
            if(runtime->valid[(first + j) / 8u] & (1u << ((first + j) % 8u))) {
              runtime->io_valid[(slot + j) / 8u] |= 1u << ((slot + j) % 8u);
            }
          }
        }
        slot += params;
      }
    }
  }

  return ranges == TUNERSTUDIO_IO_BINDINGS && slot == TUNERSTUDIO_IO_SLOTS ? E_OK : E_PARAM;
}

/* Project only the requested bytes. A read may start or end inside a float. */
static void tunerstudio_runtime_copy(const tunerstudio_runtime_t *runtime, uint8_t *packet,
    uint32_t offset, uint32_t count)
{
  const tunerstudio_io_binding_t *binding;
  uint32_t bytes;
  uint32_t size;

  if(offset < TUNERSTUDIO_IO_OFFSET) {
    bytes = MIN(count, TUNERSTUDIO_IO_OFFSET - offset);
    memcpy(packet, (const uint8_t *)runtime + offset, bytes);
    packet += bytes;
    offset += bytes;
    count -= bytes;
    if(count == 0u) {
      return;
    }
  }

  offset -= TUNERSTUDIO_IO_OFFSET;
  for(uint32_t i = 0; i < TUNERSTUDIO_IO_BINDINGS && count != 0u; i++) {
    binding = &runtime->io[i];
    size = binding->count * sizeof(float);
    if(offset >= size) {
      offset -= size;
      continue;
    }
    bytes = MIN(count, size - offset);
    if(binding->first == UINT16_MAX) {
      memset(packet, 0, bytes);
    } else {
      memcpy(packet, (const uint8_t *)&runtime->values[binding->first] + offset, bytes);
    }
    packet += bytes;
    count -= bytes;
    offset = 0u;
  }

  if(count != 0u) {
    memcpy(packet, &runtime->io_valid[offset], count);
  }
}

/* Follow the FINAL slot order used by ecu_config_common_entity(). */
static error_t tunerstudio_runtime_collect(tunerstudio_runtime_t *runtime)
{
  ecu_config_common_entity_t entities;
  ecu_config_common_entity_type_t types;
  ecu_config_common_entity_instance_t instances;
  ecu_core_runtime_value_ctx_t *params;
  ecu_runtime_param_index_t count;
  uint32_t slot = 0u;
  error_t err;

  err = ecu_config_common_get_entity_max(&entities);
  RETURN_IF(err != E_OK, err);

  memset(runtime->valid, 0, sizeof(runtime->valid));
  for(ecu_config_common_entity_t e = 0; e < entities; e++) {
    err = ecu_config_common_get_entity_type_max(e, &types);
    RETURN_IF(err != E_OK, err);

    for(ecu_config_common_entity_type_t t = 0; t < types; t++) {
      err = ecu_config_common_get_entity_type_instance_max(e, t, &instances);
      RETURN_IF(err != E_OK, err);

      for(ecu_config_common_entity_instance_t i = 0; i < instances; i++) {
        for(ecu_config_common_read_write_t rw = 0; rw < ECU_COMMON_READ_WRITE_MAX; rw++) {
          err = ecu_config_common_get_entity_type_instance_params(e, t, i, rw, &params, &count);
          RETURN_IF(err != E_OK, err);
          RETURN_IF(count > TUNERSTUDIO_RUNTIME_SLOTS - slot, E_PARAM);

          for(uint32_t j = 0u; j < count; j++, slot++) {
            if(params[j].valid) {
              runtime->values[slot] = params[j].value;
              runtime->valid[slot / 8u] |= 1u << (slot % 8u);
            } else {
              runtime->values[slot] = 0.0f;
            }
          }
        }
      }
    }
  }

  RETURN_IF(slot != TUNERSTUDIO_RUNTIME_SLOTS, E_PARAM);
  return tunerstudio_io_collect(runtime);
}

static error_t tunerstudio_runtime_read(tunerstudio_stream_t *stream, tunerstudio_rpc_t *rpc, uint8_t *packet, uint16_t *length)
{
  uint16_t offset = tunerstudio_read_u16(&packet[1]);
  uint16_t count = tunerstudio_read_u16(&packet[3]);
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(count == 0u || count > TUNERSTUDIO_BLOCK_SIZE ||
        offset + count > TUNERSTUDIO_RUNTIME_BYTES + ECU_CALIBRATION_STATUS_SIZE, err = E_PARAM);

    /* Optimized polling may skip unsubscribed ranges within a scan. */
    if(stream->runtime_next == 0u || offset < stream->runtime_next) {
      stream->runtime_next = 0u;
      err = tunerstudio_runtime_collect(&stream->runtime);
      BREAK_IF(err != E_OK);
      stream->runtime.milliseconds = HAL_GetTick();
    }

    stream->runtime_next = offset + count;
    if(offset + count > TUNERSTUDIO_RUNTIME_BYTES) {
      // The final poll can straddle the existing runtime image and the CM7 status tail.
      rpc->pos = offset < TUNERSTUDIO_RUNTIME_BYTES ? TUNERSTUDIO_RUNTIME_BYTES - offset : 0;
      if(rpc->pos) {
        tunerstudio_runtime_copy(&stream->runtime, packet, offset, rpc->pos);
      }
      rpc->address.value = 0;
      rpc->address.bitfield.type = ECU_CALIBRATION_MEMORY_TYPE_CONTROL;
      rpc->offset = offset;
      rpc->prefix = TUNERSTUDIO_RUNTIME_BYTES;
      rpc->count = count;
      rpc->chunk = count - rpc->pos;
      rpc->bytes = rpc->chunk;
      rpc->state = TUNERSTUDIO_RPC_READ;
    } else {
      tunerstudio_runtime_copy(&stream->runtime, packet, offset, count);
      *length = count;
    }

  } while(0);

  return err;
}

/* Parameter pages accept byte ranges. Only table writes require complete float cells. */
static void tunerstudio_rpc_prepare(tunerstudio_rpc_t *rpc, bool write)
{
  uint32_t remaining = rpc->count - rpc->pos;
  uint32_t cell = rpc->address.bitfield.type == ECU_CALIBRATION_MEMORY_TYPE_PARAMETER ? 1u : sizeof(float);

  rpc->prefix = write ? (rpc->offset + rpc->pos) % cell : 0u;
  rpc->chunk = MIN(remaining, sizeof(rpc->merge) - rpc->prefix);
  rpc->bytes = rpc->chunk;
  if(!write) {
    rpc->state = TUNERSTUDIO_RPC_READ;
  } else if(rpc->prefix != 0u || rpc->chunk % cell != 0u) {
    rpc->bytes = (rpc->prefix + rpc->chunk + cell - 1u) / cell * cell;
    rpc->state = TUNERSTUDIO_RPC_MERGE;
  } else {
    rpc->state = TUNERSTUDIO_RPC_WRITE;
  }
}

static error_t tunerstudio_page_request(tunerstudio_rpc_t *rpc, uint8_t *packet, uint16_t *length)
{
  ecu_calibration_memory_address_t address;
  uint16_t offset = tunerstudio_read_u16(&packet[5]);
  uint16_t count = tunerstudio_read_u16(&packet[7]);
  bool write = packet[0] == 'w';
  error_t err;

  do {
    address.value = ((uint32_t)packet[1] << 24u) | ((uint32_t)packet[2] << 16u) |
        ((uint32_t)packet[3] << 8u) | packet[4];

    BREAK_IF_ACTION(count == 0u || count > TUNERSTUDIO_BLOCK_SIZE, err = E_PARAM);

    // Generate the read-only index page directly in the shared transport buffer.
    if(address.value == TUNERSTUDIO_INDEX_PAGE) {
      BREAK_IF_ACTION(write, err = E_INVALACT);
      BREAK_IF_ACTION(offset + count > TUNERSTUDIO_INDEX_COUNT, err = E_PARAM);
      for(uint16_t i = 0; i < count; i++) {
        packet[i] = (uint8_t)(offset + i);
      }
      *length = count;
      err = E_OK;
      break;
    }

    /* TunerStudio substitutes a zero first address byte on r/w commands.
     * Reserve a nonzero wire prefix for parameter pages only. */
    if(packet[1] == (TUNERSTUDIO_PARAMETER_BASE >> 24u)) {
      address.value -= TUNERSTUDIO_PARAMETER_BASE;
    }
    err = ecu_calibration_memory_address_validate(address);
    BREAK_IF(err != E_OK);
    BREAK_IF_ACTION(address.bitfield.multimap != CALCDATA_MULTIMAP_BASE, err = E_PARAM);

    rpc->address = address;
    rpc->offset = offset;
    rpc->count = count;
    rpc->pos = 0u;

    if(write && address.bitfield.type > ECU_CALIBRATION_MEMORY_TYPE_PARAMETER &&
        address.bitfield.type <= ECU_CALIBRATION_MEMORY_TYPE_TABLE_CYLINDER &&
        rpc->count + rpc->offset % sizeof(float) > sizeof(rpc->merge)) {
      /* Only a surface can span multiple RPCs. Check the entire range first. */
      BREAK_IF_ACTION(rpc->offset < offsetof(ecu_calibration_memory_table_t, values_2d), err = E_INVALACT);
      rpc->state = TUNERSTUDIO_RPC_HEADER;
      break;
    }
    tunerstudio_rpc_prepare(rpc, write);

  } while(0);

  return err;
}

static void tunerstudio_rpc_poll(tunerstudio_ctx_t *ctx)
{
  tunerstudio_rpc_t *rpc = &ctx->rpc;
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  uint8_t *packet = arbiter->payload;
  uint32_t offset = rpc->offset + rpc->pos - rpc->prefix;
  uint32_t end;
  uint16_t length = 0u;
  bool write = rpc->state != TUNERSTUDIO_RPC_READ;
  error_t err;

  if(!rpc->in_flight && arbiter->state != TUNERSTUDIO_ARBITER_PROCESSING) {
    rpc->state = TUNERSTUDIO_RPC_IDLE;
    return;
  }

  switch(rpc->state) {
    case TUNERSTUDIO_RPC_HEADER:
      err = ecu_calibration_memory_get_header(rpc->address, &rpc->header);
      break;
    case TUNERSTUDIO_RPC_READ:
      err = ecu_calibration_memory_read(rpc->address, offset, &packet[rpc->pos], rpc->bytes);
      break;
    case TUNERSTUDIO_RPC_WRITE:
      err = ecu_calibration_memory_write(rpc->address, offset, &packet[TUNERSTUDIO_PAGE_HEADER + rpc->pos], rpc->bytes);
      break;
    case TUNERSTUDIO_RPC_MERGE:
      err = ecu_calibration_memory_read(rpc->address, offset, rpc->merge, rpc->bytes);
      break;
    case TUNERSTUDIO_RPC_WRITE_MERGED:
      err = ecu_calibration_memory_write(rpc->address, offset, rpc->merge, rpc->bytes);
      break;
    default:
      err = E_PARAM;
      break;
  }
  rpc->in_flight = err == E_AGAIN;
  if(err == E_BUSY && HAL_GetTick() - arbiter->last_activity >= TUNERSTUDIO_TIMEOUT_MS) {
    err = E_TIMEOUT;
  }
  if(rpc->in_flight || err == E_BUSY) {
    return;
  }

  /* Finish the outstanding call on reset, never start its next chunk. */
  if(arbiter->state != TUNERSTUDIO_ARBITER_PROCESSING) {
    rpc->state = TUNERSTUDIO_RPC_IDLE;
    return;
  }

  do {
    BREAK_IF(err != E_OK);
    if(rpc->state == TUNERSTUDIO_RPC_HEADER) {
      end = offsetof(ecu_calibration_memory_table_t, values_2d) +
          rpc->header.size_x * rpc->header.size_y * sizeof(float);
      BREAK_IF_ACTION(rpc->offset + rpc->count > end, err = E_INVALACT);
      tunerstudio_rpc_prepare(rpc, true);
      return;
    }
    if(rpc->state == TUNERSTUDIO_RPC_MERGE) {
      memcpy(&rpc->merge[rpc->prefix], &packet[TUNERSTUDIO_PAGE_HEADER + rpc->pos], rpc->chunk);
      rpc->state = TUNERSTUDIO_RPC_WRITE_MERGED;
      return;
    }
    rpc->pos += rpc->chunk;
    if(rpc->pos < rpc->count) {
      tunerstudio_rpc_prepare(rpc, write);
      return;
    }
    if(!write) {
      length = rpc->count;
    }
  } while(0);

  rpc->state = TUNERSTUDIO_RPC_IDLE;
  tunerstudio_arbiter_complete(ctx, err, length);
}

void tunerstudio_protocol_loop(tunerstudio_ctx_t *ctx)
{
  tunerstudio_arbiter_t *arbiter = &ctx->arbiter;
  tunerstudio_rpc_t *rpc = &ctx->rpc;
  uint8_t *packet = arbiter->payload;
  uint16_t length = 0u;
  error_t err = E_OK;

  if(rpc->state != TUNERSTUDIO_RPC_IDLE) {
    tunerstudio_rpc_poll(ctx);
    return;
  }

  if(!ctx->configured || arbiter->state != TUNERSTUDIO_ARBITER_RX_READY) {
    return;
  }

  arbiter->state = TUNERSTUDIO_ARBITER_PROCESSING;
  switch(packet[0]) {
    case 'Q':
      length = sizeof(TUNERSTUDIO_SIGNATURE) - 1u;
      memcpy(packet, TUNERSTUDIO_SIGNATURE, length);
      break;
    case 'A':
      err = tunerstudio_runtime_read(&ctx->stream, rpc, packet, &length);
      if(rpc->state != TUNERSTUDIO_RPC_IDLE) {
        return;
      }
      break;
    case 'r':
    case 'w':
      err = tunerstudio_page_request(rpc, packet, &length);
      if(rpc->state != TUNERSTUDIO_RPC_IDLE) {
        return;
      }
      break;
    default:
      err = E_PARAM;
      break;
  }

  tunerstudio_arbiter_complete(ctx, err, length);
}
