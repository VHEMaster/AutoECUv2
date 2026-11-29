/**
  ******************************************************************************
  * @file    usbd_bus.h
  * @author  VHEMaster
  * @brief   USB device bus event interface.
  ******************************************************************************
  */

#ifndef __USBD_BUS_H
#define __USBD_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "usbd_def.h"

typedef struct
{
  void (* Reset)(void);
  void (* Suspend)(void);
  void (* Resume)(void);
  void (* Connect)(void);
  void (* Disconnect)(void);
} USBD_BusItfTypeDef;

/* Register before initializing the device. The callback table must remain
 * valid for the device lifetime. NULL members disable individual events.
 * Callbacks execute in the USB interrupt context.
 */
USBD_StatusTypeDef USBD_LL_RegisterBusInterface(USBD_HandleTypeDef *pdev, const USBD_BusItfTypeDef *fops);

#ifdef __cplusplus
}
#endif

#endif /* __USBD_BUS_H */
