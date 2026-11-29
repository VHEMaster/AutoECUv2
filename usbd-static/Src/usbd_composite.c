/**
  ******************************************************************************
  * @file    usbd_composite.c
  * @author  VHEMaster
  * @brief   Runtime USB configuration and WinUSB/CDC class dispatch.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "usbd_composite.h"
#include "usbd_winusb.h"
#include "usbd_ctlreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_COMPOSITE
  * @brief Composite class module.
  * @{
  */

/** @defgroup USBD_COMPOSITE_Private_Defines
  * @{
  */

#define USBD_COMPOSITE_CONFIG_MAX    (USB_WINUSB_CONFIG_DESC_SIZ + 8U + USB_CDC_CONFIG_DESC_SIZ - 9U)

/**
  * @}
  */

/** @defgroup USBD_COMPOSITE_Private_FunctionPrototypes
  * @{
  */

static uint8_t *USBD_COMPOSITE_GetFSCfgDesc(uint16_t *length);
static uint8_t USBD_COMPOSITE_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_COMPOSITE_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_COMPOSITE_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
static uint8_t USBD_COMPOSITE_EP0_RxReady(USBD_HandleTypeDef *pdev);
static uint8_t USBD_COMPOSITE_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t USBD_COMPOSITE_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);

/**
  * @}
  */

/** @defgroup USBD_COMPOSITE_Private_Variables
  * @{
  */

/* Composite interface class callbacks structure */
USBD_ClassTypeDef USBD_COMPOSITE =
{
  .Init = USBD_COMPOSITE_Init,
  .DeInit = USBD_COMPOSITE_DeInit,
  .Setup = USBD_COMPOSITE_Setup,
  .EP0_RxReady = USBD_COMPOSITE_EP0_RxReady,
  .DataIn = USBD_COMPOSITE_DataIn,
  .DataOut = USBD_COMPOSITE_DataOut,
  .GetFSConfigDescriptor = USBD_COMPOSITE_GetFSCfgDesc,
};

__ALIGN_BEGIN static uint8_t USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CONFIG_MAX] __ALIGN_END;
static uint16_t USBD_COMPOSITE_CfgDescLen;
static uint8_t vcp_enabled;
static uint8_t winusb_enabled;
static uint8_t cdc_interface;
static uint8_t cdc_bulk_ep;
static uint8_t cdc_open;
static uint8_t winusb_open;

/**
  * @}
  */

/** @defgroup USBD_COMPOSITE_Private_Functions
  * @{
  */

/**
  * @brief  Build the configuration descriptor for the selected USB functions.
  */
USBD_StatusTypeDef USBD_COMPOSITE_Configure(uint8_t vcp, uint8_t winusb)
{
  uint8_t *desc;
  uint16_t length;
  uint16_t pos;
  uint8_t *item;
  static const uint8_t config_header[] =
  {
    9U, USB_DESC_TYPE_CONFIGURATION, 0U, 0U, 0U, 1U, USBD_IDX_CONFIG_STR, 0xC0U, 0U
  };
  static const uint8_t cdc_iad[] =
  {
    8U, 0x0BU, 0U, 2U, 0x02U, 0x02U, 0x01U, USBD_IDX_VCP_STR
  };

  if (!vcp && !winusb)
  {
    return USBD_FAIL;
  }

  vcp_enabled = vcp;
  winusb_enabled = winusb;
  cdc_interface = winusb ? 1U : 0U;
  cdc_bulk_ep = winusb ? 2U : 1U;
  USBD_CDC_SetEndpoints(cdc_bulk_ep);
  USBD_COMPOSITE_CfgDescLen = sizeof(config_header);
  memcpy(USBD_COMPOSITE_CfgDesc, config_header, USBD_COMPOSITE_CfgDescLen);

  if (winusb)
  {
    desc = USBD_WINUSB.GetFSConfigDescriptor(&length);
    if (length != USB_WINUSB_CONFIG_DESC_SIZ)
    {
      return USBD_FAIL;
    }
    memcpy(&USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CfgDescLen], &desc[9], length - 9U);
    USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CfgDescLen + 8U] = USBD_IDX_WINUSB_STR;
    USBD_COMPOSITE_CfgDescLen += length - 9U;
  }

  if (vcp)
  {
    if (winusb)
    {
      memcpy(&USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CfgDescLen], cdc_iad, sizeof(cdc_iad));
      USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CfgDescLen + 2U] = cdc_interface;
      USBD_COMPOSITE_CfgDescLen += sizeof(cdc_iad);
    }

    desc = USBD_CDC.GetFSConfigDescriptor(&length);
    if (length != USB_CDC_CONFIG_DESC_SIZ || USBD_COMPOSITE_CfgDescLen + length - 9U > sizeof(USBD_COMPOSITE_CfgDesc))
    {
      return USBD_FAIL;
    }
    memcpy(&USBD_COMPOSITE_CfgDesc[USBD_COMPOSITE_CfgDescLen], &desc[9], length - 9U);

    /* Rebase the CDC interface numbers and functional references. */
    for (pos = USBD_COMPOSITE_CfgDescLen; pos < USBD_COMPOSITE_CfgDescLen + length - 9U; pos += item[0])
    {
      item = &USBD_COMPOSITE_CfgDesc[pos];
      if (item[0] < 2U || pos + item[0] > USBD_COMPOSITE_CfgDescLen + length - 9U)
      {
        return USBD_FAIL;
      }
      if (item[1] == USB_DESC_TYPE_INTERFACE && item[0] >= 9U)
      {
        item[2] += cdc_interface;
        item[8] = USBD_IDX_VCP_STR;
      }
      else if (item[1] == USB_DESC_TYPE_ENDPOINT && item[0] >= 7U)
      {
        /* CDC template uses EP2/EP3; standalone CDC uses EP1/EP2. */
        if (item[2] == CDC_IN_EP)
        {
          item[2] = 0x80U | cdc_bulk_ep;
        }
        else if (item[2] == CDC_OUT_EP)
        {
          item[2] = cdc_bulk_ep;
        }
        else if (item[2] == CDC_CMD_EP)
        {
          item[2] = 0x80U | (cdc_bulk_ep + 1U);
        }
      }
      else if (item[1] == 0x24U && item[0] >= 5U)
      {
        if (item[2] == 0x01U)
        {
          item[4] += cdc_interface;
        }
        else if (item[2] == 0x06U)
        {
          item[3] += cdc_interface;
          item[4] += cdc_interface;
        }
      }
    }
    USBD_COMPOSITE_CfgDescLen += length - 9U;
  }

  USBD_COMPOSITE_CfgDesc[2] = LOBYTE(USBD_COMPOSITE_CfgDescLen);
  USBD_COMPOSITE_CfgDesc[3] = HIBYTE(USBD_COMPOSITE_CfgDescLen);
  USBD_COMPOSITE_CfgDesc[4] = (winusb ? 1U : 0U) + (vcp ? 2U : 0U);

  return USBD_OK;
}

/**
  * @brief  Return the number of endpoint indexes including EP0.
  */
uint8_t USBD_COMPOSITE_GetEndpointCount(void)
{
  return vcp_enabled ? (winusb_enabled ? 4U : 3U) : 2U;
}

/**
  * @brief  Return the runtime full-speed configuration descriptor.
  */
static uint8_t *USBD_COMPOSITE_GetFSCfgDesc(uint16_t *length)
{
  *length = USBD_COMPOSITE_CfgDescLen;
  return USBD_COMPOSITE_CfgDesc;
}

/**
  * @brief  Deinitialize the active USB classes.
  */
static uint8_t USBD_COMPOSITE_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  if (cdc_open)
  {
    cdc_open = 0U;
    (void)USBD_CDC.DeInit(pdev, cfgidx);
  }
  if (winusb_open)
  {
    winusb_open = 0U;
    (void)USBD_WINUSB.DeInit(pdev, cfgidx);
  }
  return USBD_OK;
}

/**
  * @brief  Initialize the selected USB classes.
  */
static uint8_t USBD_COMPOSITE_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  if (winusb_enabled)
  {
    if (USBD_WINUSB.Init(pdev, cfgidx) != USBD_OK)
    {
      return USBD_FAIL;
    }
    winusb_open = 1U;
  }
  if (vcp_enabled)
  {
    cdc_open = 1U;
    if (USBD_CDC.Init(pdev, cfgidx) != USBD_OK)
    {
      (void)USBD_COMPOSITE_DeInit(pdev, cfgidx);
      return USBD_FAIL;
    }
  }
  return USBD_OK;
}

/**
  * @brief  Dispatch control requests to the selected USB classes.
  */
static uint8_t USBD_COMPOSITE_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  uint8_t recipient = req->bmRequest & 0x1FU;
  uint8_t type = req->bmRequest & USB_REQ_TYPE_MASK;
  static uint8_t zero[2];

  if (winusb_enabled && (type == USB_REQ_TYPE_VENDOR ||
      (recipient == USB_REQ_RECIPIENT_INTERFACE && req->wIndex == 0U) ||
      (recipient == USB_REQ_RECIPIENT_ENDPOINT &&
          (req->wIndex == WINUSB_IN_EP || req->wIndex == WINUSB_OUT_EP))))
  {
    return USBD_WINUSB.Setup(pdev, req);
  }

  if (vcp_enabled && cdc_open)
  {
    if (recipient == USB_REQ_RECIPIENT_INTERFACE &&
        (req->wIndex == cdc_interface || req->wIndex == cdc_interface + 1U))
    {
      if (type == USB_REQ_TYPE_STANDARD && req->wValue == 0U)
      {
        if (req->bmRequest == 0x81U && req->bRequest == USB_REQ_GET_INTERFACE && req->wLength == 1U)
        {
          return USBD_CtlSendData(pdev, zero, 1U);
        }
        if (req->bmRequest == 0x81U && req->bRequest == USB_REQ_GET_STATUS && req->wLength == 2U)
        {
          return USBD_CtlSendData(pdev, zero, 2U);
        }
        if (req->bmRequest == 0x01U && req->bRequest == USB_REQ_SET_INTERFACE && req->wLength == 0U)
        {
          return USBD_OK;
        }
      }
      if (req->wIndex == cdc_interface &&
          ((req->bmRequest == 0x21U && req->bRequest == CDC_SET_LINE_CODING && req->wLength == 7U && req->wValue == 0U) ||
           (req->bmRequest == 0xA1U && req->bRequest == CDC_GET_LINE_CODING && req->wLength == 7U && req->wValue == 0U) ||
           (req->bmRequest == 0x21U && req->bRequest == CDC_SET_CONTROL_LINE_STATE && req->wLength == 0U)))
      {
        return USBD_CDC.Setup(pdev, req);
      }
    }
    if (req->bmRequest == 0x02U && req->bRequest == USB_REQ_CLEAR_FEATURE &&
        req->wValue == USB_FEATURE_EP_HALT &&
        (req->wIndex == (0x80U | cdc_bulk_ep) || req->wIndex == cdc_bulk_ep ||
            req->wIndex == (0x80U | (cdc_bulk_ep + 1U))))
    {
      return USBD_OK;
    }
  }

  USBD_CtlError(pdev, req);
  return USBD_FAIL;
}

/**
  * @brief  Dispatch completed EP0 OUT data to CDC.
  */
static uint8_t USBD_COMPOSITE_EP0_RxReady(USBD_HandleTypeDef *pdev)
{
  if (cdc_open && pdev->request.bmRequest == 0x21U &&
      pdev->request.wIndex == cdc_interface && pdev->request.bRequest == CDC_SET_LINE_CODING)
  {
    return USBD_CDC.EP0_RxReady(pdev);
  }
  return USBD_OK;
}

/**
  * @brief  Dispatch IN transfer completion to the matching class.
  */
static uint8_t USBD_COMPOSITE_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if (winusb_open && epnum == (WINUSB_IN_EP & 0x0FU))
  {
    return USBD_WINUSB.DataIn(pdev, epnum);
  }
  if (cdc_open && epnum == cdc_bulk_ep)
  {
    return USBD_CDC.DataIn(pdev, epnum);
  }
  return USBD_OK;
}

/**
  * @brief  Dispatch OUT transfer completion to the matching class.
  */
static uint8_t USBD_COMPOSITE_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if (winusb_open && epnum == (WINUSB_OUT_EP & 0x0FU))
  {
    return USBD_WINUSB.DataOut(pdev, epnum);
  }
  if (cdc_open && epnum == cdc_bulk_ep)
  {
    return USBD_CDC.DataOut(pdev, epnum);
  }
  return USBD_FAIL;
}



/**
  * @brief  Register the composite class and the CDC application interface.
  */
USBD_StatusTypeDef USBD_COMPOSITE_Register(USBD_HandleTypeDef *pdev, USBD_CDC_ItfTypeDef *cdc, USBD_WINUSB_ItfTypeDef *winusb)
{
  if (USBD_RegisterClass(pdev, &USBD_COMPOSITE) != USBD_OK)
  {
    return USBD_FAIL;
  }
  if (winusb_enabled && USBD_WINUSB_RegisterInterface(pdev, winusb) != USBD_OK)
  {
    return USBD_FAIL;
  }
  if (vcp_enabled && USBD_CDC_RegisterInterface(pdev, cdc) != USBD_OK)
  {
    return USBD_FAIL;
  }
  return USBD_OK;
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

