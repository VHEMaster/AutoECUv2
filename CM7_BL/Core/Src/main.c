/*
 * Bootloader entry point. All communication runs on CM7.
 */
#include "main.h"
#include "bootloader_boot.h"
#include "bootloader_storage.h"
#include "internal_flash.h"
#include "bootloader_memory.h"
#include "config_flash.h"
#include "middlelayer_comm.h"
#include "config_comm.h"
#include "uds_programming.h"
#include "uds.h"

static qspi_ctx_t bootloader_qspi;

void bootloader_hw_init(void);
void bootloader_comm_hw_init(void);

static error_t bootloader_init_storage(void)
{
  error_t err = ecu_devices_flash_init(ECU_DEVICE_FLASH_1, &bootloader_qspi);
  uint32_t started = HAL_GetTick();

  if(err == E_OK) {
    do {
      err = qspi_reset(&bootloader_qspi);
      if(err == E_AGAIN) {
        qspi_loop_fast(&bootloader_qspi);
        if((uint32_t)(HAL_GetTick() - started) >= 3000u) {
          err = E_TIMEOUT;
        }
      }
    } while(err == E_AGAIN);
  }
  if(err == E_OK) {
    err = bootloader_storage_init(&bootloader_qspi);
  }

  return err;
}

static error_t bootloader_session_prepare(uds_session_type_t session)
{
  if(session != UDS_SESSION_DEFAULT || !bootloader_boot_application_valid()) {
    return E_INVALACT;
  }
  return bootloader_boot_prepare();
}

static void bootloader_session_transition(uds_session_type_t session)
{
  if(session == UDS_SESSION_DEFAULT) {
    if(bootloader_boot_reset(BOOTLOADER_REQUEST_APPLICATION) != E_OK) {
      Error_Handler();
    }
  }
}

int main(void)
{
  bootloader_request_t request = bootloader_boot_request_get();
  bool valid = false;
  const uds_programming_init_t programming = {
      .invalidate = bootloader_storage_invalidate,
      .erase_start = internal_flash_erase_start,
      .erase_poll = internal_flash_erase_poll,
      .write = bootloader_memory_write,
      .read = bootloader_memory_read,
      .complete = bootloader_storage_complete,
      .is_valid = bootloader_storage_is_valid,
      .qspi_erase_start = bootloader_storage_qspi_erase_start,
      .qspi_erase_poll = bootloader_storage_qspi_erase_poll,
  };

  if(request == BOOTLOADER_REQUEST_APPLICATION && bootloader_boot_application_valid()) {
    bootloader_boot_application_start();
  }

  bootloader_hw_init();
  if(bootloader_init_storage() == E_OK) {
    if(bootloader_storage_is_valid(&valid) == E_OK && valid &&
        request != BOOTLOADER_REQUEST_PROGRAMMING && bootloader_boot_application_valid()) {
      (void)bootloader_boot_reset(BOOTLOADER_REQUEST_APPLICATION);
    }
  }

  bootloader_comm_hw_init();
  if(uds_programming_init(&programming) != E_OK ||
      uds_session_register_transition(bootloader_session_prepare, bootloader_session_transition) != E_OK ||
      middlelayer_comm_init() != E_OK ||
      ecu_comm_configure_defaults() != E_OK) {
    Error_Handler();
  }

  while(1) {
    middlelayer_comm_loop_main();
    middlelayer_comm_loop_comm();
    middlelayer_comm_loop_slow();
  }
}
