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
