#include "usbd_composite.h"
#include "usbd_vendor.h"
#include "usbd_ctlreq.h"

#define USBD_COMPOSITE_CONFIG_MAX    (9u + 23u + 8u + USB_CDC_CONFIG_DESC_SIZ - 9u)

__ALIGN_BEGIN static uint8_t config_desc[USBD_COMPOSITE_CONFIG_MAX] __ALIGN_END;
static uint16_t config_length;
static uint8_t vcp_enabled;
static uint8_t winusb_enabled;
static uint8_t cdc_interface;
static uint8_t cdc_bulk_ep;
static uint8_t cdc_open;
static uint8_t vendor_open;

USBD_StatusTypeDef USBD_COMPOSITE_Configure(uint8_t vcp, uint8_t winusb)
{
  uint8_t *desc;
  uint16_t length;
  uint16_t pos;
  uint8_t *item;
  static const uint8_t config_header[] = {
    9u, USB_DESC_TYPE_CONFIGURATION, 0u, 0u, 0u, 1u, USBD_IDX_CONFIG_STR, 0xC0u, 0u
  };
  static const uint8_t cdc_iad[] = {
    8u, 0x0Bu, 0u, 2u, 0x02u, 0x02u, 0x01u, USBD_IDX_VCP_STR
  };

  if(!vcp && !winusb) {
    return USBD_FAIL;
  }

  vcp_enabled = vcp;
  winusb_enabled = winusb;
  cdc_interface = winusb ? 1u : 0u;
  cdc_bulk_ep = winusb ? 2u : 1u;
  USBD_CDC_SetEndpoints(cdc_bulk_ep);
  config_length = sizeof(config_header);
  memcpy(config_desc, config_header, config_length);

  if(winusb) {
    desc = USBD_VENDOR.GetFSConfigDescriptor(&length);
    if(length != 32u) {
      return USBD_FAIL;
    }
    memcpy(&config_desc[config_length], &desc[9], length - 9u);
    config_desc[config_length + 8u] = USBD_IDX_WINUSB_STR;
    config_length += length - 9u;
  }

  if(vcp) {
    if(winusb) {
      memcpy(&config_desc[config_length], cdc_iad, sizeof(cdc_iad));
      config_desc[config_length + 2u] = cdc_interface;
      config_length += sizeof(cdc_iad);
    }

    desc = USBD_CDC.GetFSConfigDescriptor(&length);
    if(length != USB_CDC_CONFIG_DESC_SIZ || config_length + length - 9u > sizeof(config_desc)) {
      return USBD_FAIL;
    }
    memcpy(&config_desc[config_length], &desc[9], length - 9u);

    /* Rebase the CDC interface numbers and functional references. */
    for(pos = config_length; pos < config_length + length - 9u; pos += item[0]) {
      item = &config_desc[pos];
      if(item[0] < 2u || pos + item[0] > config_length + length - 9u) {
        return USBD_FAIL;
      }
      if(item[1] == USB_DESC_TYPE_INTERFACE && item[0] >= 9u) {
        item[2] += cdc_interface;
        item[8] = USBD_IDX_VCP_STR;
      } else if(item[1] == USB_DESC_TYPE_ENDPOINT && item[0] >= 7u) {
        /* CDC template uses EP2/EP3; standalone CDC uses EP1/EP2. */
        if(item[2] == CDC_IN_EP) {
          item[2] = 0x80u | cdc_bulk_ep;
        } else if(item[2] == CDC_OUT_EP) {
          item[2] = cdc_bulk_ep;
        } else if(item[2] == CDC_CMD_EP) {
          item[2] = 0x80u | (cdc_bulk_ep + 1u);
        }
      } else if(item[1] == 0x24u && item[0] >= 5u) {
        if(item[2] == 0x01u) {
          item[4] += cdc_interface;
        } else if(item[2] == 0x06u) {
          item[3] += cdc_interface;
          item[4] += cdc_interface;
        }
      }
    }
    config_length += length - 9u;
  }

  config_desc[2] = LOBYTE(config_length);
  config_desc[3] = HIBYTE(config_length);
  config_desc[4] = (winusb ? 1u : 0u) + (vcp ? 2u : 0u);

  return USBD_OK;
}

uint8_t USBD_COMPOSITE_GetEndpointCount(void)
{
  return vcp_enabled ? (winusb_enabled ? 4u : 3u) : 2u;
}

static uint8_t *composite_get_config(uint16_t *length)
{
  *length = config_length;
  return config_desc;
}

static uint8_t composite_deinit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  if(cdc_open) {
    cdc_open = 0u;
    (void)USBD_CDC.DeInit(pdev, cfgidx);
  }
  if(vendor_open) {
    vendor_open = 0u;
    (void)USBD_VENDOR.DeInit(pdev, cfgidx);
  }
  return USBD_OK;
}

static uint8_t composite_init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  if(winusb_enabled) {
    if(USBD_VENDOR.Init(pdev, cfgidx) != USBD_OK) {
      return USBD_FAIL;
    }
    vendor_open = 1u;
  }
  if(vcp_enabled) {
    cdc_open = 1u;
    if(USBD_CDC.Init(pdev, cfgidx) != USBD_OK) {
      (void)composite_deinit(pdev, cfgidx);
      return USBD_FAIL;
    }
  }
  return USBD_OK;
}

static uint8_t composite_setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  uint8_t recipient = req->bmRequest & 0x1Fu;
  uint8_t type = req->bmRequest & USB_REQ_TYPE_MASK;
  static uint8_t zero[2];

  if(winusb_enabled && (type == USB_REQ_TYPE_VENDOR ||
      (recipient == USB_REQ_RECIPIENT_INTERFACE && req->wIndex == 0u) ||
      (recipient == USB_REQ_RECIPIENT_ENDPOINT &&
          (req->wIndex == USBD_VENDOR_EP_IN || req->wIndex == USBD_VENDOR_EP_OUT)))) {
    return USBD_VENDOR.Setup(pdev, req);
  }

  if(vcp_enabled && cdc_open) {
    if(recipient == USB_REQ_RECIPIENT_INTERFACE &&
        (req->wIndex == cdc_interface || req->wIndex == cdc_interface + 1u)) {
      if(type == USB_REQ_TYPE_STANDARD && req->wValue == 0u) {
        if(req->bmRequest == 0x81u && req->bRequest == USB_REQ_GET_INTERFACE && req->wLength == 1u) {
          return USBD_CtlSendData(pdev, zero, 1u);
        }
        if(req->bmRequest == 0x81u && req->bRequest == USB_REQ_GET_STATUS && req->wLength == 2u) {
          return USBD_CtlSendData(pdev, zero, 2u);
        }
        if(req->bmRequest == 0x01u && req->bRequest == USB_REQ_SET_INTERFACE && req->wLength == 0u) {
          return USBD_OK;
        }
      }
      if(req->wIndex == cdc_interface &&
          ((req->bmRequest == 0x21u && req->bRequest == CDC_SET_LINE_CODING && req->wLength == 7u && req->wValue == 0u) ||
           (req->bmRequest == 0xA1u && req->bRequest == CDC_GET_LINE_CODING && req->wLength == 7u && req->wValue == 0u) ||
           (req->bmRequest == 0x21u && req->bRequest == CDC_SET_CONTROL_LINE_STATE && req->wLength == 0u))) {
        return USBD_CDC.Setup(pdev, req);
      }
    }
    if(req->bmRequest == 0x02u && req->bRequest == USB_REQ_CLEAR_FEATURE &&
        req->wValue == USB_FEATURE_EP_HALT &&
        (req->wIndex == (0x80u | cdc_bulk_ep) || req->wIndex == cdc_bulk_ep ||
            req->wIndex == (0x80u | (cdc_bulk_ep + 1u)))) {
      return USBD_OK;
    }
  }

  USBD_CtlError(pdev, req);
  return USBD_FAIL;
}

static uint8_t composite_ep0_rx(USBD_HandleTypeDef *pdev)
{
  if(cdc_open && pdev->request.bmRequest == 0x21u &&
      pdev->request.wIndex == cdc_interface && pdev->request.bRequest == CDC_SET_LINE_CODING) {
    return USBD_CDC.EP0_RxReady(pdev);
  }
  return USBD_OK;
}

static uint8_t composite_data_in(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if(vendor_open && epnum == (USBD_VENDOR_EP_IN & 0x0Fu)) {
    return USBD_VENDOR.DataIn(pdev, epnum);
  }
  if(cdc_open && epnum == cdc_bulk_ep) {
    return USBD_CDC.DataIn(pdev, epnum);
  }
  return USBD_OK;
}

static uint8_t composite_data_out(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  if(vendor_open && epnum == (USBD_VENDOR_EP_OUT & 0x0Fu)) {
    return USBD_VENDOR.DataOut(pdev, epnum);
  }
  if(cdc_open && epnum == cdc_bulk_ep) {
    return USBD_CDC.DataOut(pdev, epnum);
  }
  return USBD_FAIL;
}

USBD_ClassTypeDef USBD_COMPOSITE = {
  .Init = composite_init,
  .DeInit = composite_deinit,
  .Setup = composite_setup,
  .EP0_RxReady = composite_ep0_rx,
  .DataIn = composite_data_in,
  .DataOut = composite_data_out,
  .GetFSConfigDescriptor = composite_get_config,
};

USBD_StatusTypeDef USBD_COMPOSITE_Register(USBD_HandleTypeDef *pdev, USBD_CDC_ItfTypeDef *cdc)
{
  if(USBD_RegisterClass(pdev, &USBD_COMPOSITE) != USBD_OK) {
    return USBD_FAIL;
  }
  if(vcp_enabled && USBD_CDC_RegisterInterface(pdev, cdc) != USBD_OK) {
    return USBD_FAIL;
  }
  return USBD_OK;
}
