/*
 * lwipdrv_private.h
 *
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_LWIPDRV_INC_LWIPDRV_PRIVATE_H_
#define COMMUNICATION_LWIPDRV_INC_LWIPDRV_PRIVATE_H_

#include "lwipdrv.h"

void lwipdrv_ppp_fsm(lwipdrv_ctx_t *ctx);
void lwipdrv_transport_select(lwipdrv_ctx_t *ctx);
void lwipdrv_transport_switch(lwipdrv_ctx_t *ctx);
void lwipdrv_usb_poll(lwipdrv_ctx_t *ctx);
void lwipdrv_transport_poll(lwipdrv_ctx_t *ctx);
void lwipdrv_rs422_receive(lwipdrv_ctx_t *ctx);
void lwipdrv_winusb_receive(lwipdrv_ctx_t *ctx);
void lwipdrv_vcp_receive(lwipdrv_ctx_t *ctx);
void lwipdrv_services_poll(lwipdrv_ctx_t *ctx);

#endif /* COMMUNICATION_LWIPDRV_INC_LWIPDRV_PRIVATE_H_ */
