/*
 * config_comm.h
 *
 *  Created on: Oct 23, 2025
 *      Author: vhemaster
 */

#ifndef CONFIG_COMMUNICATION_INC_CONFIG_COMM_H_
#define CONFIG_COMMUNICATION_INC_CONFIG_COMM_H_

#include "errors.h"
#if defined(CORE_CM4) || defined(BOOTLOADER)
#include "can.h"
#include "kwp.h"
#include "isotp.h"
#include "uds.h"
#include "obd2.h"
#include "router.h"
#include "signals.h"
#include "rs422.h"
#include "lwipdrv.h"
#include "doip.h"
#include "tunerstudio.h"
#include "usb.h"
#endif /* CORE_CM4 || BOOTLOADER */

#include "config_comm_types.h"

typedef void (*ecu_comm_loop_func_t)(void *ctx);

error_t ecu_comm_init(void);
void ecu_comm_loop_main(void);
void ecu_comm_loop_slow(void);
void ecu_comm_loop_comm(void);

error_t ecu_comm_set_comm_initialized(ecu_comm_type_t type, ecu_comm_instance_t instance, bool initialized);
error_t ecu_comm_get_comm_initialized(ecu_comm_type_t type, ecu_comm_instance_t instance, bool *initialized);
error_t ecu_comm_set_comm_enabled(ecu_comm_type_t type, ecu_comm_instance_t instance, bool enabled);
error_t ecu_comm_get_comm_enabled(ecu_comm_type_t type, ecu_comm_instance_t instance, bool *enabled);

#if defined(CORE_CM4) || defined(BOOTLOADER)
error_t ecu_comm_get_comm_ctx(ecu_comm_type_t type, ecu_comm_instance_t instance, void **ctx);

error_t ecu_comm_get_can_ctx(ecu_comm_can_t instance, can_ctx_t **ctx);
error_t ecu_comm_get_kwp_ctx(ecu_comm_kwp_t instance, kwp_ctx_t **ctx);
error_t ecu_comm_get_isotp_ctx(ecu_comm_isotp_t instance, isotp_ctx_t **ctx);
error_t ecu_comm_get_uds_ctx(ecu_comm_uds_t instance, uds_ctx_t **ctx);
error_t ecu_comm_get_obd2_ctx(ecu_comm_obd2_t instance, obd2_ctx_t **ctx);
error_t ecu_comm_get_router_ctx(ecu_comm_router_t instance, router_ctx_t **ctx);
error_t ecu_comm_get_signals_ctx(ecu_comm_signals_t instance, signals_ctx_t **ctx);
error_t ecu_comm_get_rs422_ctx(ecu_comm_rs422_t instance, rs422_ctx_t **ctx);
error_t ecu_comm_get_lwipdrv_ctx(ecu_comm_lwipdrv_t instance, lwipdrv_ctx_t **ctx);
error_t ecu_comm_get_doip_ctx(ecu_comm_doip_t instance, doip_ctx_t **ctx);
error_t ecu_comm_get_tunerstudio_ctx(ecu_comm_tunerstudio_t instance, tunerstudio_ctx_t **ctx);
error_t ecu_comm_get_usb_ctx(ecu_comm_usb_t instance, usb_ctx_t **ctx);
#endif /* CORE_CM4 || BOOTLOADER */

#endif /* CONFIG_COMMUNICATION_INC_CONFIG_COMM_H_ */
