/*
 * uds_programming.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifdef BOOTLOADER

#include "uds_programming.h"

#define UDS_PROGRAMMING_WORDS_COUNT ((BOOTLOADER_FLASH_END - BOOTLOADER_CM7_ADDRESS) / BOOTLOADER_WORD_SIZE)

typedef enum {
  UDS_PROGRAMMING_STATE_IDLE = 0,
  UDS_PROGRAMMING_STATE_ERASING,
  UDS_PROGRAMMING_STATE_ERASED,
  UDS_PROGRAMMING_STATE_DOWNLOAD,
  UDS_PROGRAMMING_STATE_READY,
  UDS_PROGRAMMING_STATE_FAILED,
  UDS_PROGRAMMING_STATE_COMPLETED,
}uds_programming_state_t;

typedef struct {
    uds_programming_init_t init;
    bool initialized;
    uds_programming_state_t state;
    uint64_t owner;
    time_us_t owner_time;
    bool qspi_erasing;
    bool qspi_erase_result_ready;
    error_t qspi_erase_result;

    uint32_t address;
    uint32_t remaining;
    uint32_t next_address;
    uint8_t block_counter;

    uint16_t last_length;
    uint8_t last_data[UDS_PROGRAMMING_BLOCK_SIZE];

    bool cm7_vector_written;
    bool cm4_vector_written;
    uint32_t pending_words;
    uint8_t pending_read[(UDS_PROGRAMMING_WORDS_COUNT + 7u) / 8u];
}uds_programming_ctx_t;

static uds_programming_ctx_t uds_programming_ctx;

static uint32_t uds_programming_read_u32(const uint8_t *data)
{
  return ((uint32_t)data[0] << 24u) | ((uint32_t)data[1] << 16u) |
      ((uint32_t)data[2] << 8u) | (uint32_t)data[3];
}

static void uds_programming_clear_transfer(void)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;

  ctx->address = 0u;
  ctx->remaining = 0u;
  ctx->next_address = BOOTLOADER_CM7_ADDRESS;
  ctx->block_counter = 1u;
  ctx->last_length = 0u;
  ctx->cm7_vector_written = false;
  ctx->cm4_vector_written = false;
  ctx->pending_words = 0u;
  memset(ctx->pending_read, 0u, sizeof(ctx->pending_read));
}

static void uds_programming_set_pending(uint32_t address, uint16_t length, bool pending)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uint32_t index = (address - BOOTLOADER_CM7_ADDRESS) / BOOTLOADER_WORD_SIZE;
  uint32_t count = length / BOOTLOADER_WORD_SIZE;

  for(uint32_t i = 0u; i < count; i++, index++) {
    uint8_t mask = 1u << (index & 7u);
    uint8_t *value = &ctx->pending_read[index >> 3u];

    if(pending) {
      if(!(*value & mask)) {
        *value |= mask;
        ctx->pending_words++;
      }
    } else if(*value & mask) {
      *value &= (uint8_t)~mask;
      ctx->pending_words--;
    }
  }
}

error_t uds_programming_init(const uds_programming_init_t *init)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(init == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init->invalidate == NULL || init->erase_start == NULL || init->erase_poll == NULL ||
        init->write == NULL || init->read == NULL || init->complete == NULL || init->is_valid == NULL ||
        init->qspi_erase_start == NULL || init->qspi_erase_poll == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->initialized, err = E_INVALACT);

    memset(ctx, 0u, sizeof(*ctx));
    memcpy(&ctx->init, init, sizeof(*init));
    ctx->initialized = true;

  } while(0);

  return err;
}

void uds_programming_loop(void)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  error_t err;
  time_us_t now;

  do {
    BREAK_IF(!ctx->initialized || ctx->owner == 0u);

    now = time_now_us();

    if(ctx->qspi_erasing) {
      err = ctx->init.qspi_erase_poll();
      BREAK_IF(err == E_AGAIN);
      ctx->qspi_erasing = false;
      ctx->qspi_erase_result = err;
      ctx->qspi_erase_result_ready = true;
      ctx->owner_time = now;
    } else if(ctx->state == UDS_PROGRAMMING_STATE_ERASING) {
      err = ctx->init.erase_poll();
      BREAK_IF(err == E_AGAIN || err == E_BUSY);
      ctx->state = err == E_OK ? UDS_PROGRAMMING_STATE_ERASED : UDS_PROGRAMMING_STATE_FAILED;
      ctx->owner_time = now;
    } else if(time_diff(now, ctx->owner_time) >= UDS_PROGRAMMING_OWNER_TIMEOUT) {
      ctx->owner = 0u;
      ctx->qspi_erase_result_ready = false;
      ctx->state = UDS_PROGRAMMING_STATE_IDLE;
      uds_programming_clear_transfer();
    }

  } while(0);
}

void uds_programming_touch(uint64_t owner)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;

  if(ctx->initialized && owner != 0u && ctx->owner == owner) {
    ctx->owner_time = time_now_us();
  }
}

static uds_response_code_t uds_programming_erase(uint64_t owner)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;

  do {
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_COMPLETED, code = UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_ERASING,
        code = UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);

    ctx->owner = owner;
    ctx->owner_time = time_now_us();
    uds_programming_clear_transfer();

    if(ctx->init.invalidate() != E_OK || ctx->init.erase_start() != E_OK) {
      ctx->state = UDS_PROGRAMMING_STATE_FAILED;
      code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
      break;
    }

    ctx->state = UDS_PROGRAMMING_STATE_ERASING;
    code = UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING;

  } while(0);

  return code;
}

uds_response_code_t uds_programming_erase_result(uint64_t owner)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR;

  if(ctx->initialized && owner != 0u && ctx->owner == owner) {
    if(ctx->qspi_erasing) {
      return UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING;
    }
    if(ctx->qspi_erase_result_ready) {
      ctx->qspi_erase_result_ready = false;
      return ctx->qspi_erase_result == E_OK ? UDS_RESPONSE_OK : UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
    }
    switch(ctx->state) {
      case UDS_PROGRAMMING_STATE_ERASING:
        code = UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING;
        break;
      case UDS_PROGRAMMING_STATE_ERASED:
        code = UDS_RESPONSE_OK;
        break;
      case UDS_PROGRAMMING_STATE_FAILED:
        code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        break;
      default:
        break;
    }
  }

  return code;
}

static uds_response_code_t uds_programming_download(const uint8_t *data, uint16_t length)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;
  uint32_t address;
  uint32_t size;

  do {
    BREAK_IF_ACTION(length != 11u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
    BREAK_IF_ACTION(data[1] != 0u || data[2] != 0x44u, code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
    BREAK_IF_ACTION(ctx->state != UDS_PROGRAMMING_STATE_ERASED &&
        ctx->state != UDS_PROGRAMMING_STATE_READY, code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

    address = uds_programming_read_u32(&data[3]);
    size = uds_programming_read_u32(&data[7]);

    BREAK_IF_ACTION(!bootloader_internal_range_valid(address, size) || address < ctx->next_address,
        code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);

    ctx->address = address;
    ctx->remaining = size;
    ctx->last_length = 0u;
    ctx->block_counter = 1u;
    ctx->state = UDS_PROGRAMMING_STATE_DOWNLOAD;

  } while(0);

  return code;
}

static uds_response_code_t uds_programming_transfer(const uint8_t *data, uint16_t length)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;
  uint16_t size;
  uint16_t expected;

  do {
    BREAK_IF_ACTION(length <= 2u || length > UDS_PROGRAMMING_BLOCK_SIZE + 2u,
        code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
    BREAK_IF_ACTION(ctx->state != UDS_PROGRAMMING_STATE_DOWNLOAD, code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

    size = length - 2u;

    if(ctx->last_length != 0u && data[1] == (uint8_t)(ctx->block_counter - 1u)) {
      if(size != ctx->last_length || memcmp(&data[2], ctx->last_data, size) != 0) {
        code = UDS_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER;
      }
      break;
    }

    BREAK_IF_ACTION(data[1] != ctx->block_counter, code = UDS_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);

    expected = MIN(ctx->remaining, UDS_PROGRAMMING_BLOCK_SIZE);
    BREAK_IF_ACTION(size != expected, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);

    if(ctx->init.write(ctx->address, &data[2], size) != E_OK) {
      ctx->state = UDS_PROGRAMMING_STATE_FAILED;
      code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
      break;
    }

    uds_programming_set_pending(ctx->address, size, true);
    if(ctx->address <= BOOTLOADER_CM7_ADDRESS && ctx->address + size >= BOOTLOADER_CM7_ADDRESS + 8u) {
      ctx->cm7_vector_written = true;
    }
    if(ctx->address <= BOOTLOADER_CM4_ADDRESS && ctx->address + size >= BOOTLOADER_CM4_ADDRESS + 8u) {
      ctx->cm4_vector_written = true;
    }

    memcpy(ctx->last_data, &data[2], size);
    ctx->last_length = size;
    ctx->address += size;
    ctx->remaining -= size;
    ctx->block_counter++;

  } while(0);

  return code;
}

static bool uds_programming_qspi_request(const uint8_t *data, uint16_t length)
{
  bool qspi = false;

  switch(data[0]) {
    case UDS_SID_ROUTINE_CONTROL:
      qspi = length >= 4u && data[2] == (UDS_PROGRAMMING_QSPI_ERASE_ROUTINE >> 8u) &&
          data[3] == (UDS_PROGRAMMING_QSPI_ERASE_ROUTINE & 0xFFu);
      break;
    case UDS_SID_READ_MEMORY_BY_ADDRESS:
      qspi = length >= 6u && uds_programming_read_u32(&data[2]) >= BOOTLOADER_QSPI_ADDRESS;
      break;
    case UDS_SID_WRITE_MEMORY_BY_ADDRESS:
      qspi = true;
      break;
    default:
      break;
  }

  return qspi;
}

static uds_response_code_t uds_programming_qspi_handle(uint64_t owner, const uint8_t *data,
    uint16_t length, uint8_t *response, uint16_t *response_length)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;
  error_t err = E_OK;
  uint32_t address;
  uint32_t size;

  do {
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_ERASING || ctx->state == UDS_PROGRAMMING_STATE_DOWNLOAD,
        code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_COMPLETED, code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

    switch(data[0]) {
      case UDS_SID_ROUTINE_CONTROL:
        BREAK_IF_ACTION(length != 8u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(data[1] != 1u, code = UDS_RESPONSE_SUBFUNCTION_NOT_SUPPORTED);
        address = uds_programming_read_u32(&data[4]);
        BREAK_IF_ACTION(!bootloader_qspi_range_valid(address, BOOTLOADER_QSPI_SECTOR_SIZE, true) ||
            address % BOOTLOADER_QSPI_SECTOR_SIZE != 0u, code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        ctx->owner = owner;
        err = ctx->init.qspi_erase_start(address);
        if(err == E_OK) {
          ctx->qspi_erasing = true;
          code = UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING;
        }
        break;

      case UDS_SID_READ_MEMORY_BY_ADDRESS:
        BREAK_IF_ACTION(length != 10u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(data[1] != 0x44u, code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        address = uds_programming_read_u32(&data[2]);
        size = uds_programming_read_u32(&data[6]);
        BREAK_IF_ACTION(size > UDS_PROGRAMMING_BLOCK_SIZE ||
            !bootloader_qspi_range_valid(address, size, false), code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        ctx->owner = owner;
        err = ctx->init.read(address, &response[1], size);
        if(err == E_OK) {
          *response_length = size + 1u;
        }
        break;

      case UDS_SID_WRITE_MEMORY_BY_ADDRESS:
        BREAK_IF_ACTION(length <= 10u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(data[1] != 0x44u, code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        address = uds_programming_read_u32(&data[2]);
        size = uds_programming_read_u32(&data[6]);
        BREAK_IF_ACTION(size != length - 10u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(size > UDS_PROGRAMMING_BLOCK_SIZE ||
            !bootloader_qspi_page_valid(address, size),
            code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        ctx->owner = owner;
        err = ctx->init.write(address, &data[10], size);
        if(err == E_OK) {
          memcpy(&response[1], &data[1], 9u);
          *response_length = 10u;
        }
        break;

      default:
        code = UDS_RESPONSE_SERVICE_NOT_SUPPORTED;
        break;
    }

    if(ctx->owner == owner) {
      uds_programming_touch(owner);
    }

    if(err != E_OK) {
      code = err == E_INVALACT ? UDS_RESPONSE_CONDITIONS_NOT_CORRECT :
          UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
    }
    if(code == UDS_RESPONSE_OK) {
      response[0] = data[0] + UDS_RESPONSE_POSITIVE_OFFSET;
    }

  } while(0);

  return code;
}

uds_response_code_t uds_programming_request(uint64_t owner, const uint8_t *data, uint16_t length,
    uint8_t *response, uint16_t *response_length)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;
  uint16_t capacity;
  uint32_t address;
  uint32_t size;

  do {
    BREAK_IF_ACTION(response_length == NULL, code = UDS_RESPONSE_GENERAL_REJECT);
    capacity = *response_length;
    *response_length = 0u;
    BREAK_IF_ACTION(data == NULL || response == NULL || length == 0u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
    BREAK_IF_ACTION(!ctx->initialized || owner == 0u, code = UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
    BREAK_IF_ACTION(capacity < UDS_PROGRAMMING_BLOCK_SIZE + 1u, code = UDS_RESPONSE_RESPONSE_TOO_LONG);
    BREAK_IF_ACTION(ctx->owner != 0u && ctx->owner != owner, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);

    BREAK_IF_ACTION(ctx->qspi_erasing || ctx->qspi_erase_result_ready, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);

    if(uds_programming_qspi_request(data, length)) {
      code = uds_programming_qspi_handle(owner, data, length, response, response_length);
      break;
    }

    if(data[0] == UDS_SID_ROUTINE_CONTROL) {
      BREAK_IF_ACTION(length != 4u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
      BREAK_IF_ACTION(data[1] != 1u, code = UDS_RESPONSE_SUBFUNCTION_NOT_SUPPORTED);
      BREAK_IF_ACTION(data[2] != (UDS_PROGRAMMING_ERASE_ROUTINE >> 8u) ||
          data[3] != (UDS_PROGRAMMING_ERASE_ROUTINE & 0xFFu), code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);

      code = uds_programming_erase(owner);
      break;
    }

    BREAK_IF_ACTION(ctx->owner == 0u, code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_ERASING, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);
    BREAK_IF_ACTION(ctx->state == UDS_PROGRAMMING_STATE_FAILED || ctx->state == UDS_PROGRAMMING_STATE_COMPLETED,
        code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

    uds_programming_touch(owner);
    response[0] = data[0] + UDS_RESPONSE_POSITIVE_OFFSET;

    switch(data[0]) {
      case UDS_SID_REQUEST_DOWNLOAD:
        code = uds_programming_download(data, length);
        if(code == UDS_RESPONSE_OK) {
          response[1] = 0x20u;
          response[2] = (UDS_PROGRAMMING_BLOCK_SIZE + 2u) >> 8u;
          response[3] = (UDS_PROGRAMMING_BLOCK_SIZE + 2u) & 0xFFu;
          *response_length = 4u;
        }
        break;
      case UDS_SID_TRANSFER_DATA:
        code = uds_programming_transfer(data, length);
        if(code == UDS_RESPONSE_OK) {
          response[1] = data[1];
          *response_length = 2u;
        }
        break;
      case UDS_SID_REQUEST_TRANSFER_EXIT:
        BREAK_IF_ACTION(length != 1u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(ctx->state != UDS_PROGRAMMING_STATE_DOWNLOAD || ctx->remaining != 0u,
            code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

        ctx->next_address = ctx->address;
        ctx->state = UDS_PROGRAMMING_STATE_READY;
        *response_length = 1u;
        break;
      case UDS_SID_READ_MEMORY_BY_ADDRESS:
        BREAK_IF_ACTION(length != 10u, code = UDS_RESPONSE_INVALID_MESSAGE_LENGTH_OR_FORMAT);
        BREAK_IF_ACTION(data[1] != 0x44u, code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
        BREAK_IF_ACTION(ctx->state != UDS_PROGRAMMING_STATE_READY, code = UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);

        address = uds_programming_read_u32(&data[2]);
        size = uds_programming_read_u32(&data[6]);
        BREAK_IF_ACTION(size > UDS_PROGRAMMING_BLOCK_SIZE || !bootloader_internal_range_valid(address, size),
            code = UDS_RESPONSE_REQUEST_OUT_OF_RANGE);

        if(ctx->init.read(address, &response[1], size) != E_OK) {
          code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
          break;
        }

        uds_programming_set_pending(address, size, false);
        *response_length = size + 1u;
        break;
      default:
        code = UDS_RESPONSE_SERVICE_NOT_SUPPORTED;
        break;
    }

  } while(0);

  return code;
}

uds_response_code_t uds_programming_complete(uint64_t owner)
{
  uds_programming_ctx_t *ctx = &uds_programming_ctx;
  uds_response_code_t code = UDS_RESPONSE_OK;

  do {
    BREAK_IF_ACTION(!ctx->initialized || owner == 0u, code = UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
    BREAK_IF_ACTION(ctx->owner != 0u && ctx->owner != owner, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);
    BREAK_IF_ACTION(ctx->qspi_erasing || ctx->qspi_erase_result_ready, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);
    BREAK_IF(ctx->state == UDS_PROGRAMMING_STATE_COMPLETED);
    if(ctx->state == UDS_PROGRAMMING_STATE_IDLE) {
      bool valid = false;
      BREAK_IF_ACTION(ctx->init.is_valid(&valid) != E_OK, code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
      BREAK_IF_ACTION(!valid, code = UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
      ctx->owner = owner;
      ctx->state = UDS_PROGRAMMING_STATE_COMPLETED;
      uds_programming_touch(owner);
      break;
    }
    BREAK_IF_ACTION(ctx->owner != owner, code = UDS_RESPONSE_BUSY_REPEAT_REQUEST);
    BREAK_IF_ACTION(ctx->state != UDS_PROGRAMMING_STATE_READY || ctx->pending_words != 0u ||
        !ctx->cm7_vector_written || !ctx->cm4_vector_written, code = UDS_RESPONSE_CONDITIONS_NOT_CORRECT);

    if(ctx->init.complete() != E_OK) {
      ctx->state = UDS_PROGRAMMING_STATE_FAILED;
      code = UDS_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
      break;
    }

    ctx->state = UDS_PROGRAMMING_STATE_COMPLETED;
    uds_programming_touch(owner);

  } while(0);

  return code;
}

#endif /* BOOTLOADER */
