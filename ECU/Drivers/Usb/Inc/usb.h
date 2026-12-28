/*
 * usb.h
 *
 *  Created on: 25 нояб. 2026 г.
 *      Author: VHEMaster
 */

#ifndef DRIVERS_USB_INC_USB_H_
#define DRIVERS_USB_INC_USB_H_

#include "common.h"
#include "versioned_usb.h"
#include "usb_fsm.h"
#include "time.h"

typedef struct {
    uint8_t *winusb_rx_packet;
    uint8_t *winusb_tx_packet;
    uint8_t *winusb_rx_buffer;
    uint8_t *winusb_tx_buffer;
    uint32_t winusb_rx_packet_size;
    uint32_t winusb_tx_packet_size;
    uint32_t winusb_rx_buffer_size;
    uint32_t winusb_tx_buffer_size;

    uint16_t vid;
    uint16_t pid_composite;
    uint16_t pid_winusb;
    uint16_t pid_vcp;

    uint16_t langid;
    /* NUL-terminated ASCII strings must remain valid for the USB instance lifetime. */
    const char *manufacturer_string;
    const char *product_string;
    const char *product_string_winusb;
    const char *product_string_vcp;
    const char *configuration_string;
    const char *interface_string_winusb;
    const char *interface_string_vcp;

    uint8_t *vcp_rx_packet;
    uint8_t *vcp_tx_packet;
    uint8_t *vcp_rx_buffer;
    uint8_t *vcp_tx_buffer;
    uint32_t vcp_rx_packet_size;
    uint32_t vcp_tx_packet_size;
    uint32_t vcp_rx_buffer_size;
    uint32_t vcp_tx_buffer_size;
}usb_init_ctx_t;

typedef enum {
  USB_VCP_FSM_DETACHED = 0,
  USB_VCP_FSM_WAIT_RX,
  USB_VCP_FSM_CONNECTED_RX,
  USB_VCP_FSM_CONNECTED_DTR,
  USB_VCP_FSM_WAIT_DTR,
}usb_vcp_fsm_t;

typedef struct {
    usb_vcp_fsm_t fsm;
    uint32_t generation;
    uint32_t ring_generation;
    bool rx_armed;
    bool tx_busy;
    uint32_t rx_read_pointer;
    uint32_t rx_write_pointer;
    uint32_t tx_read_pointer;
    uint32_t tx_write_pointer;
    uint32_t tx_length;
    uint32_t dtr_generation;
    uint32_t dtr_ring_generation;
    uint32_t tx_overflows;
    uint32_t rx_drops;
    uint32_t reset_count;
}usb_vcp_ctx_t;

typedef struct usb_ctx_tag {
    usb_init_ctx_t init;
    usb_config_t config;
    usb_fsm_t fsm;
    bool request_init;
    bool request_reset;
    bool request_reconnect;
    bool bus_suspend_pending;
    error_t request_errcode;

    bool initialized;
    bool configured;

    uint32_t uid[3];
    bool attached;
    uint32_t generation;
    uint32_t ring_generation;
    bool rx_armed;
    bool tx_busy;
    bool tx_zlp;

    uint32_t rx_read_pointer;
    uint32_t rx_write_pointer;

    uint32_t tx_read_pointer;
    uint32_t tx_write_pointer;
    uint32_t tx_length;

    uint32_t tx_overflows;
    uint32_t rx_drops;
    uint32_t reset_count;

    usb_vcp_ctx_t vcp;
    time_us_t disconnect_time;

}usb_ctx_t;

error_t usb_init(usb_ctx_t *ctx, const usb_init_ctx_t *init_ctx);
error_t usb_configure(usb_ctx_t *ctx, const usb_config_t *config, const uint32_t uid[3]);
error_t usb_reset(usb_ctx_t *ctx);
error_t usb_reconnect(usb_ctx_t *ctx);

void usb_loop_main(usb_ctx_t *ctx);

error_t usb_winusb_tx(usb_ctx_t *ctx, const void *buffer, uint32_t length);
error_t usb_winusb_rx(usb_ctx_t *ctx, void *buffer, uint32_t *p_length);

/* Release a borrowed span in the same main-loop iteration, before usb_loop_main(). */
error_t usb_winusb_rx_nocopy(usb_ctx_t *ctx, const void **p_buffer, uint32_t *p_length);
error_t usb_winusb_rx_release(usb_ctx_t *ctx, uint32_t length);

bool usb_winusb_is_connected(const usb_ctx_t *ctx);
uint32_t usb_winusb_get_generation(const usb_ctx_t *ctx);

uint32_t usb_vcp_tx_available(const usb_ctx_t *ctx);
error_t usb_vcp_tx(usb_ctx_t *ctx, const void *buffer, uint32_t length);
error_t usb_vcp_rx(usb_ctx_t *ctx, void *buffer, uint32_t *p_length);
error_t usb_vcp_rx_nocopy(usb_ctx_t *ctx, const void **p_buffer, uint32_t *p_length);
error_t usb_vcp_rx_release(usb_ctx_t *ctx, uint32_t length);
void usb_vcp_rx_discard(usb_ctx_t *ctx);
bool usb_vcp_is_attached(const usb_ctx_t *ctx);
bool usb_vcp_is_connected(const usb_ctx_t *ctx);
uint32_t usb_vcp_get_generation(const usb_ctx_t *ctx);

#endif /* DRIVERS_USB_INC_USB_H_ */
