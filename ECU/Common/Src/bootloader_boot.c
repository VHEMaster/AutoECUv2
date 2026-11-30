/*
 * bootloader_boot.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#include "bootloader_boot.h"
#ifdef BOOTLOADER
#include "internal_flash.h"
#endif /* BOOTLOADER */

#define BOOTLOADER_REQUEST_REGISTER        RTC_BKP_DR30
#define BOOTLOADER_REQUEST_CHECK_REGISTER  RTC_BKP_DR31
#define BOOTLOADER_REQUEST_MAGIC           0x424C0000u

error_t bootloader_boot_prepare(void)
{
  __HAL_RCC_RTC_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();

  for(uint32_t i = 0u; i < 100000u; i++) {
    if(PWR->CR1 & PWR_CR1_DBP) {
      return E_OK;
    }
  }

  return E_TIMEOUT;
}

error_t bootloader_boot_reset(bootloader_request_t request)
{
  RTC_HandleTypeDef rtc = { .Instance = RTC };
  error_t err = E_OK;
  uint32_t value;

  do {
    BREAK_IF_ACTION(request != BOOTLOADER_REQUEST_PROGRAMMING &&
        request != BOOTLOADER_REQUEST_APPLICATION, err = E_PARAM);
    err = bootloader_boot_prepare();
    BREAK_IF(err != E_OK);

    value = BOOTLOADER_REQUEST_MAGIC | (uint32_t)request;
    HAL_RTCEx_BKUPWrite(&rtc, BOOTLOADER_REQUEST_REGISTER, 0u);
    HAL_RTCEx_BKUPWrite(&rtc, BOOTLOADER_REQUEST_CHECK_REGISTER, ~value);
    HAL_RTCEx_BKUPWrite(&rtc, BOOTLOADER_REQUEST_REGISTER, value);
    __DSB();

    BREAK_IF_ACTION(HAL_RTCEx_BKUPRead(&rtc, BOOTLOADER_REQUEST_REGISTER) != value ||
        HAL_RTCEx_BKUPRead(&rtc, BOOTLOADER_REQUEST_CHECK_REGISTER) != ~value, err = E_IO);

    __HAL_RCC_CLEAR_RESET_FLAGS();
    __DSB();
    NVIC_SystemReset();

  } while(0);

  return err;
}

#ifdef BOOTLOADER
bootloader_request_t bootloader_boot_request_get(void)
{
  RTC_HandleTypeDef rtc = { .Instance = RTC };
  uint32_t value;
  uint32_t check;
  bootloader_request_t request = BOOTLOADER_REQUEST_NONE;

  do {
    BREAK_IF(bootloader_boot_prepare() != E_OK);

    value = HAL_RTCEx_BKUPRead(&rtc, BOOTLOADER_REQUEST_REGISTER);
    check = HAL_RTCEx_BKUPRead(&rtc, BOOTLOADER_REQUEST_CHECK_REGISTER);

    HAL_RTCEx_BKUPWrite(&rtc, BOOTLOADER_REQUEST_REGISTER, 0u);
    HAL_RTCEx_BKUPWrite(&rtc, BOOTLOADER_REQUEST_CHECK_REGISTER, 0u);
    __DSB();
    BREAK_IF(HAL_RTCEx_BKUPRead(&rtc, BOOTLOADER_REQUEST_REGISTER) != 0u);

    if(value == ~check) {
      if(value == (BOOTLOADER_REQUEST_MAGIC | BOOTLOADER_REQUEST_APPLICATION) &&
          __HAL_RCC_GET_FLAG(RCC_FLAG_SFTR1ST)) {
        request = BOOTLOADER_REQUEST_APPLICATION;
      } else if(value == (BOOTLOADER_REQUEST_MAGIC | BOOTLOADER_REQUEST_PROGRAMMING) &&
          (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTR1ST) || __HAL_RCC_GET_FLAG(RCC_FLAG_SFTR2ST))) {
        request = BOOTLOADER_REQUEST_PROGRAMMING;
      }
    }

  } while(0);

  return request;
}

static bool bootloader_boot_vector_valid(uint32_t address, uint32_t end, uint32_t stack_start, uint32_t stack_end)
{
  uint32_t vectors[BOOTLOADER_WORD_SIZE / sizeof(uint32_t)];
  uint32_t stack;
  uint32_t entry;

  if(internal_flash_read(address, (uint8_t *)vectors, sizeof(vectors)) != E_OK) {
    return false;
  }
  stack = vectors[0];
  entry = vectors[1];

  return stack > stack_start && stack <= stack_end && (stack & 7u) == 0u &&
      (entry & 1u) != 0u && (entry & ~1u) >= address && (entry & ~1u) < end;
}

bool bootloader_boot_application_valid(void)
{
  return bootloader_boot_vector_valid(BOOTLOADER_CM7_ADDRESS, BOOTLOADER_CM4_ADDRESS,
      BOOTLOADER_CM7_STACK_START, BOOTLOADER_CM7_STACK_END) &&
      bootloader_boot_vector_valid(BOOTLOADER_CM4_ADDRESS, BOOTLOADER_FLASH_END,
      BOOTLOADER_CM4_STACK_START, BOOTLOADER_CM4_STACK_END);
}

/* Called after a system reset, before HAL_Init or starting any peripherals. */
__attribute__((naked, noreturn)) void bootloader_boot_application_start(void)
{
  __asm volatile (
      "ldr r0, =%c0\n"
      "ldr r1, [r0]\n"
      "ldr r2, [r0, #4]\n"
      "ldr r3, =0xE000ED08\n"
      "str r0, [r3]\n"
      "dsb\n"
      "isb\n"
      "msr msp, r1\n"
      "cpsie i\n"
      "bx r2\n"
      : : "i" (BOOTLOADER_CM7_ADDRESS));
}
#endif /* BOOTLOADER */
