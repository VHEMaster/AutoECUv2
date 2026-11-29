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

/** @defgroup usbd_winusb_Exported_Types
  * @{
  */

typedef struct
{
  int8_t (* Init)(void);
  int8_t (* DeInit)(void);
  uint8_t (* Control)(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
  int8_t (* Receive)(uint8_t *Buf, uint32_t *Len);
  int8_t (* TransmitCplt)(uint8_t *Buf, uint32_t *Len, uint8_t epnum);
} USBD_WINUSB_ItfTypeDef;

typedef struct
{
  uint8_t *RxBuffer;
  uint8_t *TxBuffer;
  uint32_t RxLength;
  uint32_t TxLength;
} USBD_WINUSB_HandleTypeDef;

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

uint8_t USBD_WINUSB_RegisterInterface(USBD_HandleTypeDef *pdev, USBD_WINUSB_ItfTypeDef *fops);
uint8_t USBD_WINUSB_SetRxBuffer(USBD_HandleTypeDef *pdev, uint8_t *pbuff);
uint8_t USBD_WINUSB_SetTxBuffer(USBD_HandleTypeDef *pdev, uint8_t *pbuff, uint32_t length);
uint8_t USBD_WINUSB_ReceivePacket(USBD_HandleTypeDef *pdev);
uint8_t USBD_WINUSB_TransmitPacket(USBD_HandleTypeDef *pdev);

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
