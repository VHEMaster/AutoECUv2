/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : App/usbd_desc.c
  * @version        : v1.0_Cube
  * @brief          : This file implements the USB device descriptors.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_conf.h"
#include "usbd_vendor_requests.h"

/* USER CODE BEGIN INCLUDE */

/* USER CODE END INCLUDE */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* Private variables ---------------------------------------------------------*/

/* USER CODE END PV */

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @{
  */

/** @addtogroup USBD_DESC
  * @{
  */

/** @defgroup USBD_DESC_Private_TypesDefinitions USBD_DESC_Private_TypesDefinitions
  * @brief Private types.
  * @{
  */

/* USER CODE BEGIN PRIVATE_TYPES */

/* USER CODE END PRIVATE_TYPES */

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_Defines USBD_DESC_Private_Defines
  * @brief Private defines.
  * @{
  */

#define USBD_VID     1155
#define USBD_LANGID_STRING     1033
#define USBD_MANUFACTURER_STRING     "VHEMaster"
#define USBD_PID_FS     22336
#define USBD_PRODUCT_STRING_FS     "AutoECUv2"
#define USBD_PRODUCT_STRING_WINUSB     "AutoECUv2 WinUSB"
#define USBD_PRODUCT_STRING_VCP     "AutoECUv2 VCP"
#define USBD_CONFIGURATION_STRING_FS     "AutoECU USB"
#define USBD_INTERFACE_STRING_WINUSB     "AutoECUv2 WinUSB"
#define USBD_INTERFACE_STRING_VCP     "AutoECUv2 VCP"

static const char *product_string = USBD_PRODUCT_STRING_FS;

/* USER CODE BEGIN PRIVATE_DEFINES */

/* USER CODE END PRIVATE_DEFINES */

/**
  * @}
  */

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/** @defgroup USBD_DESC_Private_Macros USBD_DESC_Private_Macros
  * @brief Private macros.
  * @{
  */

/* USER CODE BEGIN PRIVATE_MACRO */

/* USER CODE END PRIVATE_MACRO */

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_FunctionPrototypes USBD_DESC_Private_FunctionPrototypes
  * @brief Private functions declaration.
  * @{
  */


static void IntToUnicode(uint32_t value, uint8_t * pbuf, uint8_t len);

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_FunctionPrototypes USBD_DESC_Private_FunctionPrototypes
  * @brief Private functions declaration for FS.
  * @{
  */

uint8_t * USBD_FS_DeviceDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_LangIDStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_ManufacturerStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_ProductStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_SerialStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_ConfigStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
uint8_t * USBD_FS_InterfaceStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *USBD_FS_UserStrDescriptor(USBD_SpeedTypeDef speed, uint8_t idx, uint16_t *length);

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_Variables USBD_DESC_Private_Variables
  * @brief Private variables.
  * @{
  */

USBD_DescriptorsTypeDef FS_Desc =
{
  USBD_FS_DeviceDescriptor
, USBD_FS_LangIDStrDescriptor
, USBD_FS_ManufacturerStrDescriptor
, USBD_FS_ProductStrDescriptor
, USBD_FS_SerialStrDescriptor
, USBD_FS_ConfigStrDescriptor
, USBD_FS_InterfaceStrDescriptor
, USBD_FS_UserStrDescriptor
, USBD_VENDOR_BOS
};

#if defined ( __ICCARM__ ) /* IAR Compiler */
  #pragma data_alignment=4
#endif /* defined ( __ICCARM__ ) */
/** USB standard device descriptor. */
__ALIGN_BEGIN uint8_t USBD_FS_DeviceDesc[USB_LEN_DEV_DESC] __ALIGN_END =
{
  0x12,                        /* bLength: device descriptor size in bytes. */
  USB_DESC_TYPE_DEVICE,        /* bDescriptorType: Device. */
  0x10, 0x02,                  /* bcdUSB: USB 2.10, including BOS support. */
  0x00,                        /* bDeviceClass: class is specified by the interface. */
  0x00,                        /* bDeviceSubClass: zero for interface-level class. */
  0x00,                        /* bDeviceProtocol: zero for interface-level class. */
  USB_MAX_EP0_SIZE,            /* bMaxPacketSize0: EP0 maximum packet size in bytes. */
  LOBYTE(USBD_VID),            /* idVendor: low byte of default VID from USBD_VID. */
  HIBYTE(USBD_VID),            /* idVendor: high byte, both bytes set by USBD_FS_SetIdentity. */
  LOBYTE(USBD_PID_FS),         /* idProduct: low byte of default PID from USBD_PID_FS. */
  HIBYTE(USBD_PID_FS),         /* idProduct: high byte, both bytes set by USBD_FS_SetIdentity. */
  0x02, 0x02,                  /* bcdDevice: device release 2.02 in BCD. */
  USBD_IDX_MFC_STR,            /* iManufacturer: manufacturer string index. */
  USBD_IDX_PRODUCT_STR,        /* iProduct: product string index. */
  0,                           /* iSerialNumber: set by USBD_FS_SetIdentity before enumeration. */
  USBD_MAX_NUM_CONFIGURATION   /* bNumConfigurations: number of available configurations. */
};

/* USB_DeviceDescriptor */

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_Variables USBD_DESC_Private_Variables
  * @brief Private variables.
  * @{
  */

#if defined ( __ICCARM__ ) /* IAR Compiler */
  #pragma data_alignment=4
#endif /* defined ( __ICCARM__ ) */

/** USB lang identifier descriptor. */
__ALIGN_BEGIN uint8_t USBD_LangIDDesc[USB_LEN_LANGID_STR_DESC] __ALIGN_END =
{
  USB_LEN_LANGID_STR_DESC,      /* bLength: header and one 16-bit language ID. */
  USB_DESC_TYPE_STRING,        /* bDescriptorType: String (index zero lists language IDs). */
  LOBYTE(USBD_LANGID_STRING),   /* wLANGID: low byte of 0x0409 (English, United States). */
  HIBYTE(USBD_LANGID_STRING)    /* wLANGID: high byte. */
};

#if defined ( __ICCARM__ ) /* IAR Compiler */
  #pragma data_alignment=4
#endif /* defined ( __ICCARM__ ) */
/* USBD_GetString writes the length, type and UTF-16LE text from the USBD_*_STRING* defines. */
__ALIGN_BEGIN uint8_t USBD_StrDesc[USBD_MAX_STR_DESC_SIZ] __ALIGN_END;

#if defined ( __ICCARM__ ) /*!< IAR Compiler */
  #pragma data_alignment=4
#endif
__ALIGN_BEGIN uint8_t USBD_StringSerial[USB_SIZ_STRING_SERIAL] __ALIGN_END = {
  USB_SIZ_STRING_SERIAL,       /* bLength: header plus 24 UTF-16LE hex characters. */
  USB_DESC_TYPE_STRING,        /* bDescriptorType: String. */
  /* USBD_FS_SetIdentity fills the text from the three UID words. */
};

/**
  * @}
  */

/** @defgroup USBD_DESC_Private_Functions USBD_DESC_Private_Functions
  * @brief Private functions.
  * @{
  */

/**
  * @brief  Return the device descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_DeviceDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  *length = sizeof(USBD_FS_DeviceDesc);
  return USBD_FS_DeviceDesc;
}

/**
  * @brief  Return the LangID string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_LangIDStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  *length = sizeof(USBD_LangIDDesc);
  return USBD_LangIDDesc;
}

/**
  * @brief  Return the product string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_ProductStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  USBD_GetString((uint8_t *)product_string, USBD_StrDesc, length);
  return USBD_StrDesc;
}

/**
  * @brief  Return the manufacturer string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_ManufacturerStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  USBD_GetString((uint8_t *)USBD_MANUFACTURER_STRING, USBD_StrDesc, length);
  return USBD_StrDesc;
}

/**
  * @brief  Return the serial number string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_SerialStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  *length = USB_SIZ_STRING_SERIAL;

  /* Update the serial number string descriptor with the data from the unique
   * ID */

  /* USER CODE BEGIN USBD_FS_SerialStrDescriptor */

  /* USER CODE END USBD_FS_SerialStrDescriptor */
  return (uint8_t *) USBD_StringSerial;
}

/**
  * @brief  Return the configuration string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_ConfigStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  if(speed == USBD_SPEED_HIGH)
  {
    USBD_GetString((uint8_t *)USBD_CONFIGURATION_STRING_FS, USBD_StrDesc, length);
  }
  else
  {
    USBD_GetString((uint8_t *)USBD_CONFIGURATION_STRING_FS, USBD_StrDesc, length);
  }
  return USBD_StrDesc;
}

/**
  * @brief  Return the interface string descriptor
  * @param  speed : Current device speed
  * @param  length : Pointer to data length variable
  * @retval Pointer to descriptor buffer
  */
uint8_t * USBD_FS_InterfaceStrDescriptor(USBD_SpeedTypeDef speed, uint16_t *length)
{
  UNUSED(speed);
  USBD_GetString((uint8_t *)USBD_INTERFACE_STRING_WINUSB, USBD_StrDesc, length);
  return USBD_StrDesc;
}

static uint8_t *USBD_FS_UserStrDescriptor(USBD_SpeedTypeDef speed, uint8_t idx, uint16_t *length)
{
  UNUSED(speed);

  if(idx == USBD_IDX_VCP_STR) {
    USBD_GetString((uint8_t *)USBD_INTERFACE_STRING_VCP, USBD_StrDesc, length);
    return USBD_StrDesc;
  }

  *length = 0u;
  return NULL;
}

/**
  * @brief  Create the serial number string descriptor
  * @param  None
  * @retval None
  */
void USBD_FS_SetMode(uint8_t vcp_enabled, uint8_t winusb_enabled)
{
  product_string = vcp_enabled ? (winusb_enabled ? USBD_PRODUCT_STRING_FS : USBD_PRODUCT_STRING_VCP) : USBD_PRODUCT_STRING_WINUSB;

  USBD_FS_DeviceDesc[2] = winusb_enabled ? 0x10u : 0x00u;
  USBD_FS_DeviceDesc[4] = vcp_enabled ? (winusb_enabled ? 0xEFu : 0x02u) : 0u;
  USBD_FS_DeviceDesc[5] = vcp_enabled ? 0x02u : 0u;
  USBD_FS_DeviceDesc[6] = vcp_enabled && winusb_enabled ? 0x01u : 0u;
  USBD_VENDOR_SetMode(vcp_enabled, winusb_enabled);
}

void USBD_FS_SetIdentity(uint16_t vid, uint16_t pid, const uint32_t uid[3])
{
  USBD_FS_DeviceDesc[8] = LOBYTE(vid);
  USBD_FS_DeviceDesc[9] = HIBYTE(vid);
  USBD_FS_DeviceDesc[10] = LOBYTE(pid);
  USBD_FS_DeviceDesc[11] = HIBYTE(pid);
  for(uint32_t i = 0; i < 3u; i++)
    IntToUnicode(uid[i], &USBD_StringSerial[2u + 16u * i], 8u);
  USBD_FS_DeviceDesc[16] = USBD_IDX_SERIAL_STR;
}

/**
  * @brief  Convert Hex 32Bits value into char
  * @param  value: value to convert
  * @param  pbuf: pointer to the buffer
  * @param  len: buffer length
  * @retval None
  */
static void IntToUnicode(uint32_t value, uint8_t * pbuf, uint8_t len)
{
  uint8_t idx = 0;

  for (idx = 0; idx < len; idx++)
  {
    if (((value >> 28)) < 0xA)
    {
      pbuf[2 * idx] = (value >> 28) + '0';
    }
    else
    {
      pbuf[2 * idx] = (value >> 28) + 'A' - 10;
    }

    value = value << 4;

    pbuf[2 * idx + 1] = 0;
  }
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

