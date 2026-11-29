/*
 * usb_private.c
 *
 *  Created on: 25 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "compiler.h"
#include "usb_private.h"
#include "usbd_winusb.h"
#include "usbd_winusb_requests.h"
#include "usbd_composite.h"
#include "usbd_bus.h"

static int8_t usb_winusb_open(void);
static int8_t usb_winusb_close(void);
static int8_t usb_winusb_received(uint8_t *buffer, uint32_t *length);
static int8_t usb_winusb_transmitted(uint8_t *buffer, uint32_t *length, uint8_t epnum);
static int8_t usb_vcp_open(void);
static int8_t usb_vcp_close(void);
static int8_t usb_vcp_control(uint8_t command, uint8_t *buffer, uint16_t length);
static int8_t usb_vcp_received(uint8_t *buffer, uint32_t *length);
static int8_t usb_vcp_transmitted(uint8_t *buffer, uint32_t *length, uint8_t epnum);
static void usb_device_disconnected_irq(void);
static void usb_device_suspended_irq(void);

static USBD_WINUSB_ItfTypeDef usb_winusb_interface = {
  .Init = usb_winusb_open,
  .DeInit = usb_winusb_close,
  .Control = USBD_WINUSB_Control,
  .Receive = usb_winusb_received,
  .TransmitCplt = usb_winusb_transmitted,
};

static USBD_CDC_ItfTypeDef usb_vcp_interface = {
  .Init = usb_vcp_open,
  .DeInit = usb_vcp_close,
  .Control = usb_vcp_control,
  .Receive = usb_vcp_received,
  .TransmitCplt = usb_vcp_transmitted,
};

static const USBD_BusItfTypeDef usb_bus_interface = {
  .Reset = usb_device_disconnected_irq,
  .Suspend = usb_device_suspended_irq,
  .Resume = NULL,
  .Connect = NULL,
  .Disconnect = usb_device_disconnected_irq,
};

static usb_ctx_t *usb_device_ctx;
static uint8_t vcp_line_coding[7] = { 0x00u, 0xC2u, 0x01u, 0x00u, 0u, 0u, 8u };

USBD_StatusTypeDef usb_register_bus_interface(USBD_HandleTypeDef *pdev)
{
  return USBD_LL_RegisterBusInterface(pdev, &usb_bus_interface);
}

USBD_StatusTypeDef usb_register_interfaces(USBD_HandleTypeDef *pdev)
{
  return USBD_COMPOSITE_Register(pdev, &usb_vcp_interface, &usb_winusb_interface);
}

void usb_set_device_ctx(usb_ctx_t *ctx)
{
  usb_device_ctx = ctx;
}

void usb_sync_rings(usb_ctx_t *ctx)
{
  uint32_t prim;

  if(ctx->ring_generation == ATOMIC_LOAD(ctx->generation)) {
    return;
  }

  prim = EnterCritical();
  ctx->rx_read_pointer = 0u;
  ctx->rx_write_pointer = 0u;
  ctx->tx_read_pointer = 0u;
  ctx->tx_write_pointer = 0u;
  ctx->rx_armed = false;
  ctx->tx_busy = false;
  ctx->tx_zlp = false;
  ctx->tx_length = 0u;
  ctx->ring_generation = ATOMIC_LOAD(ctx->generation);
  ctx->reset_count++;
  ExitCritical(prim);
}

void usb_ring_write(uint8_t *ring, uint32_t capacity, uint32_t offset, const void *data, uint32_t length)
{
  uint32_t position = offset & (capacity - 1u);
  uint32_t first = MIN(capacity - position, length);

  memcpy(ring + position, data, first);
  if(length > first) {
    memcpy(ring, (const uint8_t *)data + first, length - first);
  }
}

void usb_ring_read(const uint8_t *ring, uint32_t capacity, uint32_t offset, void *data, uint32_t length)
{
  uint32_t position = offset & (capacity - 1u);
  uint32_t first = MIN(capacity - position, length);

  memcpy(data, ring + position, first);
  if(length > first) {
    memcpy((uint8_t *)data + first, ring, length - first);
  }
}

void usb_arm_rx(usb_ctx_t *ctx, USBD_HandleTypeDef *pdev)
{
  uint32_t used;
  uint32_t prim;

  prim = EnterCritical();

  do {
    BREAK_IF(ctx->rx_armed || usb_winusb_is_connected(ctx) == false);

    used = ctx->rx_write_pointer - ctx->rx_read_pointer;
    BREAK_IF(ctx->init.winusb_rx_buffer_size - used < ctx->init.winusb_rx_packet_size);
    BREAK_IF(USBD_WINUSB_ReceivePacket(pdev) != USBD_OK);

    ctx->rx_armed = true;

  } while(0);

  ExitCritical(prim);
}

void usb_start_tx(usb_ctx_t *ctx, USBD_HandleTypeDef *pdev)
{
  uint32_t length;
  uint32_t prim;

  prim = EnterCritical();
  do {
    BREAK_IF(ctx->tx_busy || usb_winusb_is_connected(ctx) == false);
    BREAK_IF(pdev->dev_state != USBD_STATE_CONFIGURED);

    length = MIN(ctx->tx_write_pointer - ctx->tx_read_pointer, ctx->init.winusb_tx_packet_size);
    BREAK_IF(length == 0u && ctx->tx_zlp == false);

    if(length > 0u) {
      usb_ring_read(ctx->init.winusb_tx_buffer, ctx->init.winusb_tx_buffer_size, ctx->tx_read_pointer, ctx->init.winusb_tx_packet, length);
    }

    BREAK_IF(USBD_WINUSB_SetTxBuffer(pdev, ctx->init.winusb_tx_packet, length) != USBD_OK);
    BREAK_IF(USBD_WINUSB_TransmitPacket(pdev) != USBD_OK);

    ctx->tx_length = length;
    ctx->tx_busy = true;
    ctx->tx_zlp = false;

  } while(0);

  ExitCritical(prim);
}

bool usb_config_matches(const usb_ctx_t *ctx, const usb_config_t *config, const uint32_t uid[3])
{
  return ctx->config.enabled == config->enabled &&
    ctx->config.vcp_enabled == config->vcp_enabled &&
    ctx->config.winusb_enabled == config->winusb_enabled &&
    memcmp(ctx->uid, uid, sizeof(ctx->uid)) == 0;
}


static int8_t usb_winusb_open(void)
{
  usb_ctx_t *ctx = usb_device_ctx;

  if(ctx == NULL || USBD_WINUSB_SetRxBuffer(&hUsbDeviceFS, ctx->init.winusb_rx_packet) != USBD_OK) {
    return -1;
  }

  ATOMIC_POST_INCREMENT(ctx->generation, 1u);
  ATOMIC_STORE(ctx->attached, true);

  return 0;
}

static int8_t usb_winusb_close(void)
{
  usb_ctx_t *ctx = usb_device_ctx;

  if(ctx != NULL && ATOMIC_LOAD(ctx->attached)) {
    ATOMIC_STORE(ctx->attached, false);
    ATOMIC_POST_INCREMENT(ctx->generation, 1u);
  }

  return 0;
}

static int8_t usb_winusb_received(uint8_t *buffer, uint32_t *length)
{
  usb_ctx_t *ctx = usb_device_ctx;
  uint32_t used;

  do {
    BREAK_IF(usb_winusb_is_connected(ctx) == false || ctx->rx_armed == false);

    ctx->rx_armed = false;
    used = ctx->rx_write_pointer - ctx->rx_read_pointer;
    BREAK_IF(*length == 0u);
    if(*length > ctx->init.winusb_rx_packet_size || *length > ctx->init.winusb_rx_buffer_size - used) {
      ctx->rx_drops++;
      break;
    }

    usb_ring_write(ctx->init.winusb_rx_buffer, ctx->init.winusb_rx_buffer_size, ctx->rx_write_pointer, buffer, *length);
    ctx->rx_write_pointer += *length;

  } while(0);

  return 0;
}

static int8_t usb_winusb_transmitted(uint8_t *buffer, uint32_t *length, uint8_t epnum)
{
  usb_ctx_t *ctx = usb_device_ctx;

  UNUSED(buffer);
  UNUSED(length);
  UNUSED(epnum);

  do {
    BREAK_IF(usb_winusb_is_connected(ctx) == false || ctx->tx_busy == false);

    ctx->tx_read_pointer += ctx->tx_length;
    ctx->tx_zlp = ctx->tx_length != 0u && (ctx->tx_length % ctx->init.winusb_rx_packet_size) == 0u;
    ctx->tx_length = 0u;
    ctx->tx_busy = false;

  } while(0);

  return 0;
}

static int8_t usb_vcp_open(void)
{
  usb_ctx_t *ctx = usb_device_ctx;
  if(ctx == NULL || USBD_CDC_SetRxBuffer(&hUsbDeviceFS, ctx->init.vcp_rx_packet) != USBD_OK) {
    return -1;
  }

  usb_vcp_fsm_attach(ctx);

  return 0;
}

static int8_t usb_vcp_close(void)
{
  usb_ctx_t *ctx = usb_device_ctx;
  if(ctx != NULL) {
    usb_vcp_fsm_detach(ctx);
  }
  return 0;
}

static void usb_device_disconnected_irq(void)
{
  usb_ctx_t *ctx = usb_device_ctx;

  if(ctx != NULL) {
    /* Class DeInit normally did this already; both close hooks are idempotent. */
    (void)usb_winusb_close();
    (void)usb_vcp_close();
    ATOMIC_STORE(ctx->bus_suspend_pending, false);
  }
}

static void usb_device_suspended_irq(void)
{
  usb_ctx_t *ctx = usb_device_ctx;

  if(ctx != NULL && (ATOMIC_LOAD(ctx->attached) || usb_vcp_is_attached(ctx))) {
    /* With VBUS sensing disabled, cable removal may only signal suspend.
     * Stop exposing either stream immediately; tear down endpoints in main.
     */
    ATOMIC_STORE(ctx->bus_suspend_pending, true);
  }
}

static bool usb_vcp_ready(const usb_ctx_t *ctx)
{
  return ctx != NULL && ctx->configured && !ATOMIC_LOAD(ctx->bus_suspend_pending) &&
      usb_vcp_is_attached(ctx) &&
      ctx->vcp.ring_generation == ATOMIC_LOAD(ctx->vcp.generation) &&
      ctx->vcp.dtr_ring_generation == ATOMIC_LOAD(ctx->vcp.dtr_generation);
}

static int8_t usb_vcp_control(uint8_t command, uint8_t *buffer, uint16_t length)
{
  if(command == CDC_SET_LINE_CODING && length == sizeof(vcp_line_coding)) {
    memcpy(vcp_line_coding, buffer, length);
  } else if(command == CDC_GET_LINE_CODING && length == sizeof(vcp_line_coding)) {
    memcpy(buffer, vcp_line_coding, length);
  } else if(command == CDC_SET_CONTROL_LINE_STATE && length == 0u && buffer != NULL) {
    usb_ctx_t *ctx = usb_device_ctx;
    const USBD_SetupReqTypedef *req = (const USBD_SetupReqTypedef *)buffer;
    if(ctx != NULL) {
      bool dtr = (req->wValue & 1u) != 0u;
      usb_vcp_fsm_dtr(ctx, dtr);
    }
  }
  /* Line coding is stored for host compatibility; no physical UART exists. */
  return 0;
}

static int8_t usb_vcp_received(uint8_t *buffer, uint32_t *length)
{
  usb_ctx_t *ctx = usb_device_ctx;
  uint32_t used;

  do {
    BREAK_IF(ctx == NULL || !ctx->vcp.rx_armed);

    ctx->vcp.rx_armed = false;
    BREAK_IF(!usb_vcp_ready(ctx));
    BREAK_IF(!usb_vcp_fsm_can_receive(ctx));
    used = ctx->vcp.rx_write_pointer - ctx->vcp.rx_read_pointer;
    BREAK_IF(*length == 0u);
    if(*length > ctx->init.vcp_rx_packet_size || *length > ctx->init.vcp_rx_buffer_size - used) {
      ctx->vcp.rx_drops++;
      break;
    }

    usb_ring_write(ctx->init.vcp_rx_buffer, ctx->init.vcp_rx_buffer_size, ctx->vcp.rx_write_pointer, buffer, *length);
    ctx->vcp.rx_write_pointer += *length;
    /* Legacy hosts that do not assert DTR start a session with their first OUT. */
    usb_vcp_fsm_received(ctx);

  } while(0);

  return 0;
}

static int8_t usb_vcp_transmitted(uint8_t *buffer, uint32_t *length, uint8_t epnum)
{
  usb_ctx_t *ctx = usb_device_ctx;

  UNUSED(buffer);
  UNUSED(length);
  UNUSED(epnum);

  if(ctx != NULL && ctx->configured && usb_vcp_is_attached(ctx) &&
      ctx->vcp.ring_generation == ATOMIC_LOAD(ctx->vcp.generation) && ctx->vcp.tx_busy) {
    ctx->vcp.tx_read_pointer += ctx->vcp.tx_length;
    ctx->vcp.tx_length = 0u;
    ctx->vcp.tx_busy = false;
  }

  return 0;
}

static void usb_vcp_sync_rings(usb_ctx_t *ctx)
{
  if(ctx->vcp.ring_generation != ATOMIC_LOAD(ctx->vcp.generation)) {
    ctx->vcp.rx_read_pointer = 0u;
    ctx->vcp.rx_write_pointer = 0u;
    ctx->vcp.tx_read_pointer = 0u;
    ctx->vcp.tx_write_pointer = 0u;
    ctx->vcp.rx_armed = false;
    ctx->vcp.tx_busy = false;
    ctx->vcp.tx_length = 0u;
    ctx->vcp.ring_generation = ATOMIC_LOAD(ctx->vcp.generation);
    ctx->vcp.reset_count++;
  }
  if(ctx->vcp.dtr_ring_generation != ATOMIC_LOAD(ctx->vcp.dtr_generation)) {
    /* Preserve an active transfer until its completion callback. */
    ctx->vcp.rx_read_pointer = ctx->vcp.rx_write_pointer;
    ctx->vcp.tx_write_pointer = ctx->vcp.tx_read_pointer + ctx->vcp.tx_length;
    ctx->vcp.dtr_ring_generation = ATOMIC_LOAD(ctx->vcp.dtr_generation);
  }
}

static void usb_vcp_arm_rx(usb_ctx_t *ctx, USBD_HandleTypeDef *pdev)
{
  uint32_t used;

  used = ctx->vcp.rx_write_pointer - ctx->vcp.rx_read_pointer;
  if(ctx->vcp.rx_armed == false && usb_vcp_fsm_can_receive(ctx) &&
      ctx->init.vcp_rx_buffer_size - used >= ctx->init.vcp_rx_packet_size) {
    if(USBD_CDC_ReceivePacket(pdev) == USBD_OK) {
      ctx->vcp.rx_armed = true;
    }
  }
}

static void usb_vcp_start_tx(usb_ctx_t *ctx, USBD_HandleTypeDef *pdev)
{
  uint32_t length;

  do {
    BREAK_IF(!usb_vcp_is_connected(ctx) || ctx->vcp.tx_busy);
    length = MIN(ctx->vcp.tx_write_pointer - ctx->vcp.tx_read_pointer, ctx->init.vcp_tx_packet_size);
    BREAK_IF(length == 0u);

    usb_ring_read(ctx->init.vcp_tx_buffer, ctx->init.vcp_tx_buffer_size, ctx->vcp.tx_read_pointer, ctx->init.vcp_tx_packet, length);
    BREAK_IF(USBD_CDC_SetTxBuffer(pdev, ctx->init.vcp_tx_packet, length) != USBD_OK);
    BREAK_IF(USBD_CDC_TransmitPacket(pdev) != USBD_OK);

    ctx->vcp.tx_length = length;
    ctx->vcp.tx_busy = true;

  } while(0);
}

void usb_vcp_loop(usb_ctx_t *ctx, USBD_HandleTypeDef *pdev)
{
  uint32_t prim;

  prim = EnterCritical();
  do {
    usb_vcp_sync_rings(ctx);
    BREAK_IF(!usb_vcp_ready(ctx) || pdev->dev_state != USBD_STATE_CONFIGURED);

    usb_vcp_arm_rx(ctx, pdev);
    usb_vcp_start_tx(ctx, pdev);

  } while(0);
  ExitCritical(prim);
}
