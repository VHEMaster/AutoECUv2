#include "main.h"

extern QSPI_HandleTypeDef hqspi;
extern MDMA_HandleTypeDef hmdma_quadspi_fifo_th;

void FLASH_IRQHandler(void)
{
  HAL_FLASH_IRQHandler();
}

void QUADSPI_IRQHandler(void)
{
  HAL_QSPI_IRQHandler(&hqspi);
}

void MDMA_IRQHandler(void)
{
  HAL_MDMA_IRQHandler(&hmdma_quadspi_fifo_th);
}

/* The only recoverable BusFault is the precise application flash probe load.
 * The assembly wrapper passes the hardware exception frame, and its recovery
 * label returns false to internal_flash_read().
 */
extern const uint8_t bootloader_flash_probe_load[];
extern const uint8_t bootloader_flash_probe_error[];

void bootloader_flash_busfault(uint32_t *frame)
{
  const uint32_t flags = SCB->CFSR;
  const uint32_t bank1 = FLASH->SR1 & FLASH_SR_DBECCERR;
  const uint32_t bank2 = FLASH->SR2 & FLASH_SR_DBECCERR;

  if(frame[6] == (uint32_t)(uintptr_t)bootloader_flash_probe_load &&
      (flags & SCB_CFSR_PRECISERR_Msk) != 0u && (bank1 || bank2)) {
    if(bank1) {
      __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_DBECCERR_BANK1);
    }
    if(bank2) {
      __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_DBECCERR_BANK2);
    }
    SCB->CFSR = flags & (SCB_CFSR_PRECISERR_Msk | SCB_CFSR_BFARVALID_Msk);
    frame[6] = (uint32_t)(uintptr_t)bootloader_flash_probe_error;
    __DSB();
    __ISB();
  } else {
    NVIC_SystemReset();
  }
}

__attribute__((naked)) void BusFault_Handler(void)
{
  __asm volatile (
      "tst lr, #4\n"
      "ite eq\n"
      "mrseq r0, msp\n"
      "mrsne r0, psp\n"
      "b bootloader_flash_busfault\n");
}
