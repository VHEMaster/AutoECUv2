#ifndef USBD_COMPOSITE_H_
#define USBD_COMPOSITE_H_

#include "usbd_core.h"
#include "usbd_cdc.h"

extern USBD_ClassTypeDef USBD_COMPOSITE;

uint8_t USBD_COMPOSITE_GetEndpointCount(void);

USBD_StatusTypeDef USBD_COMPOSITE_Configure(uint8_t vcp_enabled, uint8_t winusb_enabled);
USBD_StatusTypeDef USBD_COMPOSITE_Register(USBD_HandleTypeDef *pdev, USBD_CDC_ItfTypeDef *cdc);

#endif /* USBD_COMPOSITE_H_ */
