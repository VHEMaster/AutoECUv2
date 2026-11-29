/**
  ******************************************************************************
  * @file    usbd_winusb.c
  * @author  VHEMaster
  * @brief   WinUSB class driver for vendor-specific USB bulk transfers.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "usbd_winusb.h"
#include "usbd_ctlreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_WINUSB
  * @brief WinUSB class module.
  * @{
  */

/** @defgroup USBD_WINUSB_Private_FunctionPrototypes
  * @{
  */

static uint8_t *USBD_WINUSB_GetFSCfgDesc(uint16_t *length);
static uint8_t USBD_WINUSB_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_WINUSB_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_WINUSB_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
static uint8_t USBD_WINUSB_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t USBD_WINUSB_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Variables
  * @{
  */

/* WinUSB interface class callbacks structure */
USBD_ClassTypeDef USBD_WINUSB =
{
  .Init = USBD_WINUSB_Init,
  .DeInit = USBD_WINUSB_DeInit,
  .Setup = USBD_WINUSB_Setup,
  .DataIn = USBD_WINUSB_DataIn,
  .DataOut = USBD_WINUSB_DataOut,
  .GetFSConfigDescriptor = USBD_WINUSB_GetFSCfgDesc,
};

/* USB WinUSB device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_WINUSB_CfgDesc[USB_WINUSB_CONFIG_DESC_SIZ] __ALIGN_END =
{
  9,                              /* bLength: configuration header size in bytes. */
  USB_DESC_TYPE_CONFIGURATION,    /* bDescriptorType: Configuration. */
  USB_WINUSB_CONFIG_DESC_SIZ, 0,                          /* wTotalLength: 9-byte configuration + 9-byte interface + two 7-byte endpoints. */
  1,                              /* bNumInterfaces: one interface. */
  1,                              /* bConfigurationValue: value used in SET_CONFIGURATION. */
  0,                              /* iConfiguration: no configuration string index. */
  0xC0,                           /* bmAttributes: mandatory bit 7 and self-powered bit 6. */
  0,                              /* bMaxPower: zero bus power, in 2 mA units. */

  9,                              /* bLength: interface descriptor size in bytes. */
  USB_DESC_TYPE_INTERFACE,        /* bDescriptorType: Interface. */
  0,                              /* bInterfaceNumber: interface 0. */
  0,                              /* bAlternateSetting: default setting. */
  2,                              /* bNumEndpoints: two endpoints beyond EP0. */
  0xFF,                           /* bInterfaceClass: vendor-specific. */
  0,                              /* bInterfaceSubClass: zero. */
  0,                              /* bInterfaceProtocol: zero. */
  0,                              /* iInterface: no interface string index. */

  7,                              /* bLength: endpoint descriptor size in bytes. */
  USB_DESC_TYPE_ENDPOINT,         /* bDescriptorType: Endpoint. */
  WINUSB_OUT_EP,             /* bEndpointAddress: endpoint 1 OUT. */
  2,                              /* bmAttributes: bulk transfer. */
  WINUSB_DATA_FS_MAX_PACKET_SIZE, 0,             /* wMaxPacketSize: full-speed bulk maximum in bytes. */
  0,                              /* bInterval: unused for full-speed bulk. */

  7,                              /* bLength: endpoint descriptor size in bytes. */
  USB_DESC_TYPE_ENDPOINT,         /* bDescriptorType: Endpoint. */
  WINUSB_IN_EP,              /* bEndpointAddress: endpoint 1 IN. */
  2,                              /* bmAttributes: bulk transfer. */
  WINUSB_DATA_FS_MAX_PACKET_SIZE, 0,             /* wMaxPacketSize: full-speed bulk maximum in bytes. */
  0                               /* bInterval: unused for full-speed bulk. */
};

/**
  * @}
  */

/** @defgroup USBD_WINUSB_Private_Functions
  * @{
  */

/**
  * @brief  Return the full-speed configuration descriptor.
  */
static uint8_t *USBD_WINUSB_GetFSCfgDesc(uint16_t *length)
{
  *length = sizeof(USBD_WINUSB_CfgDesc);
  return USBD_WINUSB_CfgDesc;
}

/**
  * @brief  Initialize the WinUSB interface and open its bulk endpoints.
  */
static uint8_t USBD_WINUSB_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  (void)cfgidx;
  if (USBD_LL_OpenEP(pdev, WINUSB_OUT_EP, USBD_EP_TYPE_BULK, WINUSB_DATA_FS_MAX_PACKET_SIZE) != USBD_OK)
  {
    return USBD_FAIL;
  }
  if (USBD_LL_OpenEP(pdev, WINUSB_IN_EP, USBD_EP_TYPE_BULK, WINUSB_DATA_FS_MAX_PACKET_SIZE) != USBD_OK)
  {
    USBD_LL_CloseEP(pdev, WINUSB_OUT_EP);
    return USBD_FAIL;
  }
  pdev->ep_out[1].is_used = 1U;
  pdev->ep_in[1].is_used = 1U;
  USBD_WINUSB_Opened(pdev);
  return USBD_OK;
}

/**
  * @brief  Deinitialize the WinUSB interface and close its endpoints.
  */
static uint8_t USBD_WINUSB_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  (void)cfgidx;
  if (pdev->ep_out[1].is_used)
  {
    USBD_LL_CloseEP(pdev, WINUSB_OUT_EP);
  }
  if (pdev->ep_in[1].is_used)
  {
    USBD_LL_CloseEP(pdev, WINUSB_IN_EP);
  }
  pdev->ep_out[1].is_used = 0U;
  pdev->ep_in[1].is_used = 0U;
  USBD_WINUSB_Closed(pdev);
  return USBD_OK;
}

/**
  * @brief  Handle WinUSB control requests.
  */
static uint8_t USBD_WINUSB_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  static uint8_t zero[2];
  if ((req->bmRequest & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_VENDOR)
  {
    if (USBD_WINUSB_Request(pdev, req) == USBD_OK)
    {
      return USBD_OK;
    }
  }
  else if (req->bmRequest == 0x81U && req->wIndex == 0U && req->wValue == 0U)
  {
    if (req->bRequest == USB_REQ_GET_INTERFACE && req->wLength == 1U)
    {
      return USBD_CtlSendData(pdev, zero, 1U);
    }
    if (req->bRequest == USB_REQ_GET_STATUS && req->wLength == 2U)
    {
      return USBD_CtlSendData(pdev, zero, 2U);
    }
  }
  else if (req->bmRequest == 0x01U && req->bRequest == USB_REQ_SET_INTERFACE &&
      req->wIndex == 0U && req->wValue == 0U && req->wLength == 0U)
  {
    return USBD_OK;
  }

  /* Core already clears the halt and sends the status stage. */
  if (req->bmRequest == 0x02U && req->bRequest == USB_REQ_CLEAR_FEATURE &&
      req->wValue == USB_FEATURE_EP_HALT && req->wLength == 0U &&
      (req->wIndex == WINUSB_IN_EP || req->wIndex == WINUSB_OUT_EP))
  {
    return USBD_OK;
  }

  USBD_CtlError(pdev, req);
  return USBD_FAIL;
}

/**
  * @brief  Handle completion of a bulk IN transfer.
  */
static uint8_t USBD_WINUSB_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if (epnum != 1U)
  {
    return USBD_FAIL;
  }
  USBD_WINUSB_Transmitted(pdev);
  return USBD_OK;
}

/**
  * @brief  Handle completion of a bulk OUT transfer.
  */
static uint8_t USBD_WINUSB_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if (epnum != 1U)
  {
    return USBD_FAIL;
  }
  USBD_WINUSB_Received(pdev, USBD_LL_GetRxDataSize(pdev, epnum));
  return USBD_OK;
}



/**
  * @brief  Prepare the OUT endpoint to receive a packet.
  */
USBD_StatusTypeDef USBD_WINUSB_ReceivePacket(USBD_HandleTypeDef *pdev, uint8_t *data, uint16_t len)
{
  if (pdev->dev_state != USBD_STATE_CONFIGURED || !pdev->ep_out[1].is_used ||
      data == NULL || len != WINUSB_DATA_FS_MAX_PACKET_SIZE)
  {
    return USBD_FAIL;
  }
  return USBD_LL_PrepareReceive(pdev, WINUSB_OUT_EP, data, len);
}

/**
  * @brief  Start a bulk IN transfer.
  */
USBD_StatusTypeDef USBD_WINUSB_TransmitPacket(USBD_HandleTypeDef *pdev, uint8_t *data, uint16_t len)
{
  if (pdev->dev_state != USBD_STATE_CONFIGURED || !pdev->ep_in[1].is_used ||
      (len && data == NULL))
  {
    return USBD_FAIL;
  }
  return USBD_LL_Transmit(pdev, WINUSB_IN_EP, data, len);
}

/**
  * @brief  Application hook called when the interface is opened.
  */
__weak void USBD_WINUSB_Opened(USBD_HandleTypeDef *pdev)
{
  (void)pdev;
}
/**
  * @brief  Application hook called when the interface is closed.
  */
__weak void USBD_WINUSB_Closed(USBD_HandleTypeDef *pdev)
{
  (void)pdev;
}
/**
  * @brief  Application hook called after receiving data.
  */
__weak void USBD_WINUSB_Received(USBD_HandleTypeDef *pdev, uint32_t len)
{
  (void)pdev;
  (void)len;
}
/**
  * @brief  Application hook called after transmitting data.
  */
__weak void USBD_WINUSB_Transmitted(USBD_HandleTypeDef *pdev)
{
  (void)pdev;
}
/**
  * @brief  Application hook for vendor-specific control requests.
  */
__weak uint8_t USBD_WINUSB_Request(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  (void)pdev;
  (void)req;
  return USBD_FAIL;
}

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */

