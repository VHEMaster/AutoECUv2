#include <assert.h>
#include <stdio.h>
#include "uds_programming.h"

time_us_t test_time;
static uint8_t flash[BOOTLOADER_FLASH_END - BOOTLOADER_CM7_ADDRESS];
static uint8_t response[UDS_DATA_LENGTH_MAX];
static uint16_t response_length;
static uint32_t writes;
static uint32_t erase_polls;
static uint32_t completed;
static bool valid = true;
static uint8_t qspi[BOOTLOADER_QSPI_SECTOR_SIZE];

static error_t invalidate(void)
{
  valid = false;
  return E_OK;
}

static error_t erase_start(void)
{
  assert(!valid);
  erase_polls = 0u;
  return E_OK;
}

static error_t erase_poll(void)
{
  if(erase_polls++ == 0u) {
    return E_AGAIN;
  }
  memset(flash, 0xFF, sizeof(flash));
  return E_OK;
}

static error_t write_flash(uint32_t address, const uint8_t *data, uint16_t length)
{
  uint32_t offset = address - BOOTLOADER_CM7_ADDRESS;

  assert(!valid);
  assert(address >= BOOTLOADER_CM7_ADDRESS && offset + length <= sizeof(flash));
  for(uint32_t i = 0u; i < length; i++) {
    assert(flash[offset + i] == 0xFFu);
  }
  memcpy(&flash[offset], data, length);
  writes++;
  return E_OK;
}

static error_t read_flash(uint32_t address, uint8_t *data, uint16_t length)
{
  uint32_t offset = address - BOOTLOADER_CM7_ADDRESS;

  assert(address >= BOOTLOADER_CM7_ADDRESS && offset + length <= sizeof(flash));
  memcpy(data, &flash[offset], length);
  return E_OK;
}

static error_t complete(void)
{
  valid = true;
  completed++;
  return E_OK;
}

static error_t is_valid(bool *result)
{
  *result = valid;
  return E_OK;
}

static error_t qspi_read(uint32_t address, uint8_t *data, uint16_t length)
{
  assert(address >= BOOTLOADER_QSPI_ADDRESS && address - BOOTLOADER_QSPI_ADDRESS + length <= sizeof(qspi));
  memcpy(data, &qspi[address - BOOTLOADER_QSPI_ADDRESS], length);
  return E_OK;
}

static error_t qspi_write(uint32_t address, const uint8_t *data, uint16_t length)
{
  assert(address >= BOOTLOADER_QSPI_ADDRESS && address - BOOTLOADER_QSPI_ADDRESS + length <= sizeof(qspi));
  memcpy(&qspi[address - BOOTLOADER_QSPI_ADDRESS], data, length);
  return E_OK;
}

static error_t memory_read(uint32_t address, uint8_t *data, uint16_t length)
{
  return address >= BOOTLOADER_QSPI_ADDRESS ? qspi_read(address, data, length) : read_flash(address, data, length);
}

static error_t memory_write(uint32_t address, const uint8_t *data, uint16_t length)
{
  return address >= BOOTLOADER_QSPI_ADDRESS ? qspi_write(address, data, length) : write_flash(address, data, length);
}

static error_t qspi_erase_start(uint32_t address)
{
  assert(address == BOOTLOADER_QSPI_ADDRESS);
  memset(qspi, 0xFF, sizeof(qspi));
  return E_OK;
}

static error_t qspi_erase_poll(void)
{
  return E_OK;
}

static uds_response_code_t request(uint64_t owner, const uint8_t *data, uint16_t length)
{
  response_length = sizeof(response);
  return uds_programming_request(owner, data, length, response, &response_length);
}

static void put_u32(uint8_t *data, uint32_t value)
{
  data[0] = value >> 24u;
  data[1] = value >> 16u;
  data[2] = value >> 8u;
  data[3] = value;
}

static uds_response_code_t download(uint64_t owner, uint32_t address, uint32_t size)
{
  uint8_t data[] = {0x34, 0x00, 0x44, 0, 0, 0, 0, 0, 0, 0, 0};

  put_u32(&data[3], address);
  put_u32(&data[7], size);
  return request(owner, data, sizeof(data));
}

static uds_response_code_t read_memory(uint64_t owner, uint32_t address, uint32_t size)
{
  uint8_t data[] = {0x23, 0x44, 0, 0, 0, 0, 0, 0, 0, 0};

  put_u32(&data[2], address);
  put_u32(&data[6], size);
  return request(owner, data, sizeof(data));
}

int main(void)
{
  const uds_programming_init_t init = {
      .invalidate = invalidate,
      .erase_start = erase_start,
      .erase_poll = erase_poll,
      .write = memory_write,
      .read = memory_read,
      .complete = complete,
      .is_valid = is_valid,
      .qspi_erase_start = qspi_erase_start,
      .qspi_erase_poll = qspi_erase_poll,
  };
  const uint8_t erase[] = {0x31, 0x01, 0xFF, 0x00};
  const uint8_t exit_transfer[] = {0x37};
  uint8_t block[UDS_PROGRAMMING_BLOCK_SIZE + 2u];

  assert(uds_programming_init(&init) == E_OK);
  assert(uds_programming_init(&init) == E_INVALACT);
  assert(download(1u, BOOTLOADER_CM7_ADDRESS, 32u) == UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);
  assert(request(1u, erase, sizeof(erase)) == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);
  assert(!valid);
  assert(request(2u, erase, sizeof(erase)) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);
  uds_programming_loop();
  assert(uds_programming_erase_result(1u) == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);
  uds_programming_loop();
  assert(uds_programming_erase_result(1u) == UDS_RESPONSE_OK);

  test_time += UDS_PROGRAMMING_OWNER_TIMEOUT;
  uds_programming_loop();
  assert(request(2u, erase, sizeof(erase)) == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);
  uds_programming_loop();
  uds_programming_loop();
  assert(uds_programming_erase_result(2u) == UDS_RESPONSE_OK);
  assert(download(1u, BOOTLOADER_CM7_ADDRESS, 32u) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);

  assert(download(2u, BOOTLOADER_FLASH_ADDRESS, 32u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(download(2u, BOOTLOADER_CM7_ADDRESS + 1u, 32u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(download(2u, BOOTLOADER_FLASH_END - 32u, 64u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(download(2u, BOOTLOADER_CM7_ADDRESS, 0xFFFFFFE0u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(download(2u, BOOTLOADER_CM7_ADDRESS, 544u) == UDS_RESPONSE_OK);
  assert(response_length == 4u && response[0] == 0x74u && response[1] == 0x20u &&
      response[2] == 0x02u && response[3] == 0x02u);

  assert(request(2u, exit_transfer, sizeof(exit_transfer)) == UDS_RESPONSE_REQUEST_SEQUENCE_ERROR);
  memset(block, 0xA5, sizeof(block));
  block[0] = 0x36;
  block[1] = 2u;
  assert(request(2u, block, sizeof(block)) == UDS_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);
  block[1] = 1u;
  assert(request(2u, block, sizeof(block)) == UDS_RESPONSE_OK);
  assert(response_length == 2u && response[0] == 0x76u && response[1] == 1u);
  assert(writes == 1u);
  assert(request(2u, block, sizeof(block)) == UDS_RESPONSE_OK);
  assert(writes == 1u);
  block[2] ^= 1u;
  assert(request(2u, block, sizeof(block)) == UDS_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);
  block[2] ^= 1u;
  block[1] = 2u;
  assert(request(2u, block, 34u) == UDS_RESPONSE_OK);
  assert(request(2u, exit_transfer, sizeof(exit_transfer)) == UDS_RESPONSE_OK);
  assert(download(2u, BOOTLOADER_CM7_ADDRESS, 32u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);

  assert(download(2u, BOOTLOADER_CM4_ADDRESS, 32u) == UDS_RESPONSE_OK);
  block[1] = 1u;
  assert(request(2u, block, 34u) == UDS_RESPONSE_OK);
  assert(request(2u, exit_transfer, sizeof(exit_transfer)) == UDS_RESPONSE_OK);

  assert(uds_programming_complete(2u) == UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
  assert(read_memory(2u, BOOTLOADER_CM7_ADDRESS, 512u) == UDS_RESPONSE_OK);
  assert(response_length == 513u && response[0] == 0x63u &&
      memcmp(&response[1], &block[2], 512u) == 0);
  assert(read_memory(2u, BOOTLOADER_CM7_ADDRESS + 512u, 32u) == UDS_RESPONSE_OK);
  assert(uds_programming_complete(2u) == UDS_RESPONSE_CONDITIONS_NOT_CORRECT);
  assert(read_memory(2u, BOOTLOADER_CM4_ADDRESS, 32u) == UDS_RESPONSE_OK);
  assert(uds_programming_complete(1u) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);
  assert(uds_programming_complete(2u) == UDS_RESPONSE_OK);
  assert(uds_programming_complete(2u) == UDS_RESPONSE_OK);
  assert(valid && completed == 1u && writes == 3u);
  assert(uds_programming_complete(1u) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);
  test_time += UDS_PROGRAMMING_OWNER_TIMEOUT;
  uds_programming_loop();

  uint8_t erase_qspi[] = {0x31, 0x01, 0xFF, 0x01, 0x90, 0, 0, 0};
  uint8_t write_qspi[] = {0x3D, 0x44, 0x90, 0, 0, 0, 0, 0, 0, 2, 0x12, 0x34};
  put_u32(&erase_qspi[4], BOOTLOADER_QSPI_WRITABLE_END);
  assert(request(3u, erase_qspi, sizeof(erase_qspi)) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  put_u32(&erase_qspi[4], BOOTLOADER_QSPI_ADDRESS + 2u);
  assert(request(3u, erase_qspi, sizeof(erase_qspi)) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  put_u32(&erase_qspi[4], BOOTLOADER_QSPI_ADDRESS);
  assert(request(3u, erase_qspi, sizeof(erase_qspi)) == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);
  assert(uds_programming_erase_result(3u) == UDS_RESPONSE_REQUEST_CORRECTLY_RECEIVED_RESPONSE_PENDING);
  assert(request(3u, write_qspi, sizeof(write_qspi)) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);
  uds_programming_loop();
  assert(uds_programming_erase_result(3u) == UDS_RESPONSE_OK);
  assert(request(4u, write_qspi, sizeof(write_qspi)) == UDS_RESPONSE_BUSY_REPEAT_REQUEST);
  assert(request(3u, write_qspi, sizeof(write_qspi)) == UDS_RESPONSE_OK);
  assert(response_length == 10u && response[0] == 0x7Du);
  assert(read_memory(3u, BOOTLOADER_QSPI_ADDRESS + 1u, 1u) == UDS_RESPONSE_OK);
  assert(response_length == 2u && response[1] == 0x34u);
  put_u32(&write_qspi[2], BOOTLOADER_QSPI_WRITABLE_END);
  assert(request(3u, write_qspi, sizeof(write_qspi)) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  put_u32(&write_qspi[2], BOOTLOADER_QSPI_ADDRESS + 511u);
  assert(request(3u, write_qspi, sizeof(write_qspi)) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(read_memory(3u, BOOTLOADER_QSPI_END, 1u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(read_memory(3u, BOOTLOADER_QSPI_END - 1u, 2u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(read_memory(3u, BOOTLOADER_QSPI_ADDRESS, 0xFFFFFFFFu) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(read_memory(3u, BOOTLOADER_QSPI_ADDRESS, 0u) == UDS_RESPONSE_REQUEST_OUT_OF_RANGE);
  assert(uds_programming_complete(3u) == UDS_RESPONSE_OK);
  assert(valid && completed == 1u && writes == 3u);

  puts("UDS programming tests passed");
  return 0;
}
