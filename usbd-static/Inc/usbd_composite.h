/**
  ******************************************************************************
  * @file    usbd_composite.h
  * @author  VHEMaster
  * @brief   Header file for the usbd_composite.c file.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_COMPOSITE_H
#define __USB_COMPOSITE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "usbd_core.h"
#include "usbd_cdc.h"
#include "usbd_winusb.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup usbd_composite
  * @brief Header file for the usbd_composite.c file.
  * @{
  */

/** @defgroup usbd_composite_Exported_Variables
  * @{
  */

extern USBD_ClassTypeDef USBD_COMPOSITE;
#define USBD_COMPOSITE_CLASS &USBD_COMPOSITE

/**
  * @}
  */

/** @defgroup usbd_composite_Exported_Functions
  * @{
  */

uint8_t USBD_COMPOSITE_GetEndpointCount(void);

USBD_StatusTypeDef USBD_COMPOSITE_Configure(uint8_t vcp_enabled, uint8_t winusb_enabled);
USBD_StatusTypeDef USBD_COMPOSITE_Register(USBD_HandleTypeDef *pdev, USBD_CDC_ItfTypeDef *cdc, USBD_WINUSB_ItfTypeDef *winusb);

/**
  * @}
  */

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USB_COMPOSITE_H */
/**
  * @}
  */
