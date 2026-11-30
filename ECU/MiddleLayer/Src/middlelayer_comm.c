/*
 * middlelayer_comm.c
 *
 *  Created on: Oct 23, 2025
 *      Author: VHEMaster
 */

#include "middlelayer_comm.h"
#include "config_comm.h"

#include "config_can.h"
#include "config_kwp.h"
#include "config_isotp.h"
#include "config_uds.h"
#include "config_obd2.h"
#include "config_router.h"
#include "config_signals.h"
#include "config_rs422.h"
#include "config_lwipdrv.h"
#include "config_doip.h"
#include "config_tunerstudio.h"
#include "config_usb.h"

#include "compiler.h"
#include "bootloader_boot.h"

#ifndef BOOTLOADER
static error_t middlelayer_comm_session_prepare(uds_session_type_t session)
{
  return session == UDS_SESSION_PROGRAMMING ? bootloader_boot_prepare() : E_INVALACT;
}

static void middlelayer_comm_session_transition(uds_session_type_t session)
{
  if(session == UDS_SESSION_PROGRAMMING) {
    (void)bootloader_boot_reset(BOOTLOADER_REQUEST_PROGRAMMING);
  }
}
#endif /* BOOTLOADER */

void middlelayer_comm_loop_main(void)
{
  ecu_comm_loop_main();
}

void middlelayer_comm_loop_slow(void)
{
  ecu_comm_loop_slow();
}

void middlelayer_comm_loop_comm(void)
{
  ecu_comm_loop_comm();
}

error_t middlelayer_comm_init(void)
{
  error_t err = E_OK;
  void *comm_ctx;

  //TODO: Create DTC of comm init
  (void)err;

  do {
    err = ecu_comm_init();
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#ifndef BOOTLOADER
    err = uds_session_register_transition(middlelayer_comm_session_prepare, middlelayer_comm_session_transition);
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#endif /* BOOTLOADER */

    for(int i = 0; i < ECU_COMM_CAN_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_CAN, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_can_init(i, (can_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_CAN, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

#ifndef BOOTLOADER
    for(int i = 0; i < ECU_COMM_KWP_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_KWP, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_kwp_init(i, (kwp_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_KWP, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#endif /* BOOTLOADER */

    for(int i = 0; i < ECU_COMM_ISOTP_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_ISOTP, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_isotp_init(i, (isotp_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_ISOTP, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int i = 0; i < ECU_COMM_UDS_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_UDS, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_uds_init(i, (uds_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_UDS, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

#ifndef BOOTLOADER
    for(int i = 0; i < ECU_COMM_OBD2_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_OBD2, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_obd2_init(i, (obd2_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_OBD2, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#endif /* BOOTLOADER */

    for(int i = 0; i < ECU_COMM_ROUTER_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_ROUTER, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_router_init(i, (router_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_ROUTER, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

#ifndef BOOTLOADER
    for(int i = 0; i < ECU_COMM_SIGNALS_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_SIGNALS, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_signals_init(i, (signals_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_SIGNALS, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#endif /* BOOTLOADER */

    for(int i = 0; i < ECU_COMM_RS422_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_RS422, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_rs422_init(i, (rs422_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_RS422, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int i = 0; i < ECU_COMM_USB_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_USB, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      err = ecu_comm_usb_init(i, (usb_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_USB, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int i = 0; i < ECU_COMM_LWIPDRV_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_LWIPDRV, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_lwipdrv_init(i, (lwipdrv_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_LWIPDRV, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

    for(int i = 0; i < ECU_COMM_DOIP_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_DOIP, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_doip_init(i, (doip_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_DOIP, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#ifndef BOOTLOADER
    for(int i = 0; i < ECU_COMM_TUNERSTUDIO_MAX; i++) {
      err = ecu_comm_get_comm_ctx(ECU_COMM_TYPE_TUNERSTUDIO, i, &comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_tunerstudio_init(i, (tunerstudio_ctx_t *)comm_ctx);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));

      err = ecu_comm_set_comm_initialized(ECU_COMM_TYPE_TUNERSTUDIO, i, true);
      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
    }
    BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
#endif /* BOOTLOADER */

  } while(0);

  return err;
}

#ifdef BOOTLOADER
#define BOOTLOADER_CONFIGURE_COMM(name, max) \
  for(int i = 0; i < (max); i++) { \
    name##_config_t config; \
    err = ecu_comm_##name##_get_default_config(i, &config); \
    BREAK_IF(err != E_OK); \
    uint32_t started = HAL_GetTick(); \
    do { \
      err = ecu_comm_##name##_configure(i, &config); \
      if(err == E_AGAIN) { \
        ecu_comm_loop_main(); \
        if((uint32_t)(HAL_GetTick() - started) >= 3000u) { \
          err = E_TIMEOUT; \
        } \
      } \
    } while(err == E_AGAIN); \
    BREAK_IF(err != E_OK); \
  } \
  BREAK_IF(err != E_OK)

error_t middlelayer_comm_bootloader_configure(void)
{
  error_t err = E_OK;

  do {
    BOOTLOADER_CONFIGURE_COMM(can, ECU_COMM_CAN_MAX);
    BOOTLOADER_CONFIGURE_COMM(rs422, ECU_COMM_RS422_MAX);
    BOOTLOADER_CONFIGURE_COMM(usb, ECU_COMM_USB_MAX);
    BOOTLOADER_CONFIGURE_COMM(isotp, ECU_COMM_ISOTP_MAX);
    BOOTLOADER_CONFIGURE_COMM(uds, ECU_COMM_UDS_MAX);
    BOOTLOADER_CONFIGURE_COMM(doip, ECU_COMM_DOIP_MAX);
    BOOTLOADER_CONFIGURE_COMM(router, ECU_COMM_ROUTER_MAX);
    BOOTLOADER_CONFIGURE_COMM(lwipdrv, ECU_COMM_LWIPDRV_MAX);
  } while(0);

  return err;
}
#undef BOOTLOADER_CONFIGURE_COMM
#endif /* BOOTLOADER */
