/*
 * usb_vcp_fsm.c
 *
 *      Author: VHEMaster
 */

#include "usb_private.h"

bool usb_vcp_fsm_connected(const usb_ctx_t *ctx)
{
  usb_vcp_fsm_t state = ATOMIC_LOAD(ctx->vcp.fsm);

  return state == USB_VCP_FSM_CONNECTED_RX || state == USB_VCP_FSM_CONNECTED_DTR;
}

bool usb_vcp_fsm_can_receive(const usb_ctx_t *ctx)
{
  switch(ATOMIC_LOAD(ctx->vcp.fsm)) {
    case USB_VCP_FSM_WAIT_RX:
    case USB_VCP_FSM_CONNECTED_RX:
    case USB_VCP_FSM_CONNECTED_DTR:
      return true;
    default:
      return false;
  }
}

void usb_vcp_fsm_attach(usb_ctx_t *ctx)
{
  ATOMIC_POST_INCREMENT(ctx->vcp.generation, 1u);
  ATOMIC_STORE(ctx->vcp.fsm, USB_VCP_FSM_WAIT_RX);
}

void usb_vcp_fsm_detach(usb_ctx_t *ctx)
{
  if(usb_vcp_is_attached(ctx)) {
    ATOMIC_STORE(ctx->vcp.fsm, USB_VCP_FSM_DETACHED);
    ATOMIC_POST_INCREMENT(ctx->vcp.generation, 1u);
  }
}

void usb_vcp_fsm_dtr(usb_ctx_t *ctx, bool dtr)
{
  switch(ATOMIC_LOAD(ctx->vcp.fsm)) {
    case USB_VCP_FSM_WAIT_RX:
    case USB_VCP_FSM_CONNECTED_RX:
    case USB_VCP_FSM_WAIT_DTR:
      if(dtr) {
        ATOMIC_STORE(ctx->vcp.fsm, USB_VCP_FSM_CONNECTED_DTR);
      }
      break;
    case USB_VCP_FSM_CONNECTED_DTR:
      if(!dtr) {
        ATOMIC_STORE(ctx->vcp.fsm, USB_VCP_FSM_WAIT_DTR);
        ATOMIC_POST_INCREMENT(ctx->vcp.dtr_generation, 1u);
      }
      break;
    default:
      break;
  }
}

void usb_vcp_fsm_received(usb_ctx_t *ctx)
{
  if(ATOMIC_LOAD(ctx->vcp.fsm) == USB_VCP_FSM_WAIT_RX) {
    ATOMIC_STORE(ctx->vcp.fsm, USB_VCP_FSM_CONNECTED_RX);
  }
}
