/**
  ******************************************************************************
  * @file    usbd_winusb.h
  * @author  VHEMaster
  * @brief   Header file for the usbd_winusb.c file.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_WINUSB_H
#define __USB_WINUSB_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "usbd_core.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup usbd_winusb
  * @brief Header file for the usbd_winusb.c file.
  * @{
  */

/** @defgroup usbd_winusb_Exported_Defines
  * @{
  */

#define WINUSB_IN_EP                                0x81U  /* EP1 for data IN */
#define WINUSB_OUT_EP                               0x01U  /* EP1 for data OUT */

#define WINUSB_DATA_FS_MAX_PACKET_SIZE              64U
#define USB_WINUSB_CONFIG_DESC_SIZ                  32U

/**
  * @}
  */

/** @defgroup usbd_winusb_Exported_Variables
  * @{
  */

extern USBD_ClassTypeDef USBD_WINUSB;
#define USBD_WINUSB_CLASS &USBD_WINUSB

/**
  * @}
  */

/** @defgroup usbd_winusb_Exported_Functions
  * @{
  */

USBD_StatusTypeDef USBD_WINUSB_ReceivePacket(USBD_HandleTypeDef *pdev, uint8_t *data, uint16_t len);
USBD_StatusTypeDef USBD_WINUSB_TransmitPacket(USBD_HandleTypeDef *pdev, uint8_t *data, uint16_t len);

/* Application hooks execute in USB IRQ context. */
void USBD_WINUSB_Opened(USBD_HandleTypeDef *pdev);
void USBD_WINUSB_Closed(USBD_HandleTypeDef *pdev);
void USBD_WINUSB_Received(USBD_HandleTypeDef *pdev, uint32_t len);
void USBD_WINUSB_Transmitted(USBD_HandleTypeDef *pdev);
uint8_t USBD_WINUSB_Request(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);

/**
  * @}
  */

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USB_WINUSB_H */
/**
  * @}
  */
