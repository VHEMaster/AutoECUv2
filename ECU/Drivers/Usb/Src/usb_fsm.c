/*
 * usb_fsm.c
 */

#include "usb.h"
#include "usb_device.h"
#include "usbd_desc.h"
#include "usbd_composite.h"
#include "usb_private.h"
#include "time.h"

void usb_fsm(usb_ctx_t *ctx)
{
  error_t err = E_OK;

  while(true) {
    switch(ctx->fsm) {
      case USB_FSM_CONDITION:
        if(ATOMIC_LOAD(ctx->request_init) == true && ATOMIC_LOAD(ctx->request_errcode) == E_AGAIN) {
          if(ctx->configured) {
            ctx->fsm = USB_FSM_STOP;
            continue;
          }
          if(!ctx->request_reset && ctx->config.enabled) {
            ctx->fsm = USB_FSM_SET_IDENTITY;
            continue;
          }

          ATOMIC_STORE(ctx->request_errcode, E_OK);
        }
        break;
      case USB_FSM_STOP:
        ctx->configured = false;
        USB_DEVICE_Stop();

        ctx->fsm = USB_FSM_DEINIT;
        continue;
      case USB_FSM_DEINIT:
        if(USB_DEVICE_DeInit() != USBD_OK) {
          err = E_FAULT;
        }
        if(err == E_OK && !ctx->request_reset && ctx->config.enabled) {
          ctx->disconnect_time = time_now_us();
          ctx->fsm = USB_FSM_DISCONNECT;
          break;
        }

        ctx->fsm = USB_FSM_CONDITION;
        ATOMIC_STORE(ctx->request_errcode, err);
        break;
      case USB_FSM_DISCONNECT:
        if(time_diff(time_now_us(), ctx->disconnect_time) < 100u * TIME_US_IN_MS) {
          break;
        }
        ctx->fsm = USB_FSM_SET_IDENTITY;
        continue;
      case USB_FSM_SET_IDENTITY:
        if(USBD_COMPOSITE_Configure(ctx->config.vcp_enabled, ctx->config.winusb_enabled) != USBD_OK) {
          ctx->fsm = USB_FSM_CONDITION;
          ATOMIC_STORE(ctx->request_errcode, E_PARAM);
          break;
        }
        USBD_FS_SetStrings(ctx->init.langid, ctx->init.manufacturer_string,
            ctx->config.vcp_enabled ? (ctx->config.winusb_enabled ? ctx->init.product_string : ctx->init.product_string_vcp) : ctx->init.product_string_winusb,
            ctx->init.configuration_string, ctx->init.interface_string_winusb, ctx->init.interface_string_vcp);
        USBD_FS_SetMode(ctx->config.vcp_enabled, ctx->config.winusb_enabled);
        USBD_FS_SetIdentity(ctx->init.vid,
            ctx->config.vcp_enabled ? (ctx->config.winusb_enabled ? ctx->init.pid_composite : ctx->init.pid_vcp) : ctx->init.pid_winusb,
            ctx->uid);

        ctx->fsm = USB_FSM_INIT;
        continue;
      case USB_FSM_INIT:
        if(usb_register_bus_interface(&hUsbDeviceFS) == USBD_OK && USB_DEVICE_Init() == USBD_OK) {
          ctx->fsm = USB_FSM_REGISTER_CLASS;
        } else {
          err = E_FAULT;
          ctx->fsm = USB_FSM_DEINIT;
        }
        continue;
      case USB_FSM_REGISTER_CLASS:
        if(usb_register_interfaces(&hUsbDeviceFS) == USBD_OK) {
          ctx->fsm = USB_FSM_START;
        } else {
          err = E_FAULT;
          ctx->fsm = USB_FSM_DEINIT;
        }
        continue;
      case USB_FSM_START:
        if(USB_DEVICE_Start() != USBD_OK) {
          err = E_FAULT;
          ctx->fsm = USB_FSM_STOP;
          continue;
        }

        ctx->configured = true;
        ctx->fsm = USB_FSM_CONDITION;
        ATOMIC_STORE(ctx->request_errcode, E_OK);
        break;
      default:
        ctx->fsm = USB_FSM_CONDITION;
        ATOMIC_STORE(ctx->request_errcode, E_FAULT);
        break;
    }
    break;
  }
}
