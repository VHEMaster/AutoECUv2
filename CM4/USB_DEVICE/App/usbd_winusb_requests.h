/**
  ******************************************************************************
  * @file    usbd_winusb_requests.h
  * @author  VHEMaster
  * @brief   WinUSB application request and Microsoft OS descriptor declarations.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_WINUSB_REQUESTS_H
#define __USB_WINUSB_REQUESTS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "usbd_core.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup usbd_winusb_requests
  * @brief WinUSB application request and Microsoft OS descriptor declarations.
  * @{
  */

#define USBD_WINUSB_MS_OS_20                           0x20U
#define USBD_WINUSB_GET_DEVICE_INFO                    0x30U
#define USBD_WINUSB_GET_LINK_STATUS                    0x31U
#define USBD_WINUSB_GET_ACTIVE_TRANSPORT               0x32U
#define USBD_WINUSB_REQUEST_CONNECTION                 0x33U
#define USBD_WINUSB_RELEASE_CONNECTION                 0x34U

uint8_t USBD_WINUSB_Control(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
void USBD_WINUSB_SetMode(uint8_t vcp_enabled, uint8_t winusb_enabled);
uint8_t *USBD_WINUSB_BOS(USBD_SpeedTypeDef speed, uint16_t *length);
void USBD_WINUSB_SetLinkStatus(uint8_t owner, uint8_t link_up, uint8_t configured);
uint8_t USBD_WINUSB_TakeRequests(void);

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USB_WINUSB_REQUESTS_H */
/**
  * @}
  */
