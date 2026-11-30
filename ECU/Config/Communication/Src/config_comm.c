/*
 * config_comm.c
 *
 *  Created on: Oct 23, 2025
 *      Author: vhemaster
 */

#include "config_comm.h"
#include "compiler.h"
#include "bool.h"
#ifdef BOOTLOADER
#include "config_can.h"
#include "config_rs422.h"
#include "config_usb.h"
#include "config_isotp.h"
#include "config_uds.h"
#include "config_doip.h"
#include "config_router.h"
#include "config_lwipdrv.h"
#endif /* BOOTLOADER */

#ifdef ECU_COMM_LOCAL

#ifdef BOOTLOADER
#define ECU_COMM_MAX (ECU_COMM_CAN_MAX + ECU_COMM_ISOTP_MAX + ECU_COMM_UDS_MAX + \
    ECU_COMM_ROUTER_MAX + ECU_COMM_RS422_MAX + ECU_COMM_LWIPDRV_MAX + ECU_COMM_DOIP_MAX + ECU_COMM_USB_MAX)
#else
#define ECU_COMM_MAX (      \
    ECU_COMM_CAN_MAX      + \
    ECU_COMM_KWP_MAX      + \
    ECU_COMM_ISOTP_MAX    + \
    ECU_COMM_UDS_MAX      + \
    ECU_COMM_OBD2_MAX     + \
    ECU_COMM_ROUTER_MAX   + \
    ECU_COMM_SIGNALS_MAX  + \
    ECU_COMM_RS422_MAX    + \
    ECU_COMM_LWIPDRV_MAX  + \
    ECU_COMM_DOIP_MAX     + \
    ECU_COMM_USB_MAX      + \
    ECU_COMM_TUNERSTUDIO_MAX)
#endif /* BOOTLOADER */

typedef enum {
  ECU_COMM_LOOP_TYPE_MAIN = 0,
  ECU_COMM_LOOP_TYPE_SLOW,
  ECU_COMM_LOOP_TYPE_COMM
}ecu_config_comm_loop_type_t;

typedef struct {
    bool initialized;
    bool enabled;
}ecu_config_comm_instance_ctx_t;

typedef struct {
    ecu_comm_type_t type;
    ecu_comm_instance_t instance;
    void *ctx;
    bool initialized;
    bool enabled;

    ecu_core_runtime_value_ctx_t *params_read_ptr;
    ecu_core_runtime_value_ctx_t *params_write_ptr;
}ecu_config_comm_config_ctx_t;

typedef struct {
#ifdef BOOTLOADER
    error_t (*configure_default)(ecu_comm_instance_t instance);
#endif /* BOOTLOADER */
    ecu_comm_loop_func_t loop_main;
    ecu_comm_loop_func_t loop_slow;
    ecu_comm_loop_func_t loop_comm;
    ecu_comm_instance_t instance_max;
    ecu_runtime_param_index_t params_read_count;
    ecu_runtime_param_index_t params_write_count;
}ecu_config_comm_if_config_ctx_t;

typedef struct {
    uint32_t instance_first;
}ecu_config_comm_if_instance_ctx_t;


typedef struct {
  ecu_config_comm_if_config_ctx_t interfaces[ECU_COMM_TYPE_MAX];
  ecu_config_comm_config_ctx_t comm[ECU_COMM_MAX];
}ecu_config_comm_config_t;

typedef struct {
    const ecu_config_comm_config_t *config;
    ecu_config_comm_if_instance_ctx_t interfaces[ECU_COMM_TYPE_MAX];
    ecu_config_comm_instance_ctx_t comm[ECU_COMM_MAX];
}ecu_config_comm_t;

static RAM_SECTION can_ctx_t ecu_config_can_ctx[ECU_COMM_CAN_MAX] = {0};
#ifndef BOOTLOADER
static RAM_SECTION kwp_ctx_t ecu_config_kwp_ctx[ECU_COMM_KWP_MAX] = {0};
#endif /* BOOTLOADER */
static RAM_SECTION isotp_ctx_t ecu_config_isotp_ctx[ECU_COMM_ISOTP_MAX] = {0};
static RAM_SECTION uds_ctx_t ecu_config_uds_ctx[ECU_COMM_UDS_MAX] = {0};
#ifndef BOOTLOADER
static RAM_SECTION obd2_ctx_t ecu_config_obd2_ctx[ECU_COMM_OBD2_MAX] = {0};
#endif /* BOOTLOADER */
static RAM_SECTION router_ctx_t ecu_config_router_ctx[ECU_COMM_ROUTER_MAX] = {0};
#ifndef BOOTLOADER
static RAM_SECTION signals_ctx_t ecu_config_signals_ctx[ECU_COMM_SIGNALS_MAX] = {0};
#endif /* BOOTLOADER */
static RAM_SECTION rs422_ctx_t ecu_config_rs422_ctx[ECU_COMM_RS422_MAX] = {0};
static RAM_SECTION lwipdrv_ctx_t ecu_config_lwipdrv_ctx[ECU_COMM_LWIPDRV_MAX] = {0};
static RAM_D3_SECTION doip_ctx_t ecu_config_doip_ctx[ECU_COMM_DOIP_MAX] = {0};
static RAM_SECTION usb_ctx_t ecu_config_usb_ctx[ECU_COMM_USB_MAX] = {0};
#ifndef BOOTLOADER
static RAM_SECTION tunerstudio_ctx_t ecu_config_tunerstudio_ctx[ECU_COMM_TUNERSTUDIO_MAX] = {0};
#endif /* BOOTLOADER */

#ifdef BOOTLOADER
static error_t ecu_comm_configure_default_can(ecu_comm_instance_t instance)
{
  can_config_t config;
  error_t err = ecu_comm_can_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_can_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_rs422(ecu_comm_instance_t instance)
{
  rs422_config_t config;
  error_t err = ecu_comm_rs422_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_rs422_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_usb(ecu_comm_instance_t instance)
{
  usb_config_t config;
  error_t err = ecu_comm_usb_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_usb_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_isotp(ecu_comm_instance_t instance)
{
  isotp_config_t config;
  error_t err = ecu_comm_isotp_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_isotp_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_uds(ecu_comm_instance_t instance)
{
  uds_config_t config;
  error_t err = ecu_comm_uds_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_uds_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_doip(ecu_comm_instance_t instance)
{
  doip_config_t config;
  error_t err = ecu_comm_doip_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_doip_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_router(ecu_comm_instance_t instance)
{
  router_config_t config;
  error_t err = ecu_comm_router_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_router_configure(instance, &config);
  }

  return err;
}

static error_t ecu_comm_configure_default_lwipdrv(ecu_comm_instance_t instance)
{
  lwipdrv_config_t config;
  error_t err = ecu_comm_lwipdrv_get_default_config(instance, &config);

  if(err == E_OK) {
    err = ecu_comm_lwipdrv_configure(instance, &config);
  }

  return err;
}
#endif /* BOOTLOADER */

static const ecu_config_comm_config_t ecu_config_comm = {
    .interfaces = {
        [ECU_COMM_TYPE_CAN] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_can,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)can_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)can_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)can_loop_comm,
            .instance_max = ECU_COMM_CAN_MAX,
        },
#ifndef BOOTLOADER
        [ECU_COMM_TYPE_KWP] = {
            .loop_slow = (ecu_comm_loop_func_t)kwp_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)kwp_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)kwp_loop_comm,
            .instance_max = ECU_COMM_KWP_MAX,
        },
#endif /* BOOTLOADER */
        [ECU_COMM_TYPE_ISOTP] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_isotp,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)isotp_loop,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_ISOTP_MAX,
        },
        [ECU_COMM_TYPE_UDS] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_uds,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)uds_loop,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_UDS_MAX,
        },
#ifndef BOOTLOADER
        [ECU_COMM_TYPE_OBD2] = {
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)obd2_loop,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_OBD2_MAX,
        },
#endif /* BOOTLOADER */
        [ECU_COMM_TYPE_ROUTER] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_router,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)router_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)router_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)router_loop_comm,
            .instance_max = ECU_COMM_ROUTER_MAX,
        },
#ifndef BOOTLOADER
        [ECU_COMM_TYPE_SIGNALS] = {
            .loop_slow = (ecu_comm_loop_func_t)signals_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)signals_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)signals_loop_comm,
            .instance_max = ECU_COMM_SIGNALS_MAX,
        },
#endif /* BOOTLOADER */
        [ECU_COMM_TYPE_RS422] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_rs422,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)rs422_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)rs422_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)rs422_loop_comm,
            .instance_max = ECU_COMM_RS422_MAX,
        },
        [ECU_COMM_TYPE_LWIPDRV] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_lwipdrv,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)lwipdrv_loop_slow,
            .loop_main = (ecu_comm_loop_func_t)lwipdrv_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)lwipdrv_loop_comm,
            .instance_max = ECU_COMM_LWIPDRV_MAX,
        },
        [ECU_COMM_TYPE_DOIP] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_doip,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)doip_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_DOIP_MAX,
        },
        [ECU_COMM_TYPE_USB] = {
#ifdef BOOTLOADER
            .configure_default = ecu_comm_configure_default_usb,
#endif /* BOOTLOADER */
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)usb_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_USB_MAX,
        },
#ifndef BOOTLOADER
        [ECU_COMM_TYPE_TUNERSTUDIO] = {
            .loop_slow = (ecu_comm_loop_func_t)NULL,
            .loop_main = (ecu_comm_loop_func_t)tunerstudio_loop_main,
            .loop_comm = (ecu_comm_loop_func_t)NULL,
            .instance_max = ECU_COMM_TUNERSTUDIO_MAX,
        },
#endif /* BOOTLOADER */
    },
    .comm = {
        {
            .type = ECU_COMM_TYPE_CAN,
            .instance = ECU_COMM_CAN_1,
            .ctx = &ecu_config_can_ctx[ECU_COMM_CAN_1],
        },
#ifndef BOOTLOADER
        {
            .type = ECU_COMM_TYPE_KWP,
            .instance = ECU_COMM_KWP_1,
            .ctx = &ecu_config_kwp_ctx[ECU_COMM_KWP_1],
        },
#endif /* BOOTLOADER */
        {
            .type = ECU_COMM_TYPE_ISOTP,
            .instance = ECU_COMM_ISOTP_1,
            .ctx = &ecu_config_isotp_ctx[ECU_COMM_ISOTP_1],
        },
        {
            .type = ECU_COMM_TYPE_ISOTP,
            .instance = ECU_COMM_ISOTP_2,
            .ctx = &ecu_config_isotp_ctx[ECU_COMM_ISOTP_2],
        },
        {
            .type = ECU_COMM_TYPE_UDS,
            .instance = ECU_COMM_UDS_1,
            .ctx = &ecu_config_uds_ctx[ECU_COMM_UDS_1],
        },
        {
            .type = ECU_COMM_TYPE_UDS,
            .instance = ECU_COMM_UDS_2,
            .ctx = &ecu_config_uds_ctx[ECU_COMM_UDS_2],
        },
        {
            .type = ECU_COMM_TYPE_UDS,
            .instance = ECU_COMM_UDS_3,
            .ctx = &ecu_config_uds_ctx[ECU_COMM_UDS_3],
        },
#ifndef BOOTLOADER
        {
            .type = ECU_COMM_TYPE_OBD2,
            .instance = ECU_COMM_OBD2_1,
            .ctx = &ecu_config_obd2_ctx[ECU_COMM_OBD2_1],
        },
        {
            .type = ECU_COMM_TYPE_OBD2,
            .instance = ECU_COMM_OBD2_2,
            .ctx = &ecu_config_obd2_ctx[ECU_COMM_OBD2_2],
        },
        {
            .type = ECU_COMM_TYPE_OBD2,
            .instance = ECU_COMM_OBD2_3,
            .ctx = &ecu_config_obd2_ctx[ECU_COMM_OBD2_3],
        },
#endif /* BOOTLOADER */
        {
            .type = ECU_COMM_TYPE_ROUTER,
            .instance = ECU_COMM_ROUTER_1,
            .ctx = &ecu_config_router_ctx[ECU_COMM_ROUTER_1],
        },
#ifndef BOOTLOADER
        {
            .type = ECU_COMM_TYPE_SIGNALS,
            .instance = ECU_COMM_SIGNALS_1,
            .ctx = &ecu_config_signals_ctx[ECU_COMM_SIGNALS_1],
        },
#endif /* BOOTLOADER */
        {
            .type = ECU_COMM_TYPE_RS422,
            .instance = ECU_COMM_RS422_1,
            .ctx = &ecu_config_rs422_ctx[ECU_COMM_RS422_1],
        },
        {
            .type = ECU_COMM_TYPE_LWIPDRV,
            .instance = ECU_COMM_LWIPDRV_1,
            .ctx = &ecu_config_lwipdrv_ctx[ECU_COMM_LWIPDRV_1],
        },
        {
            .type = ECU_COMM_TYPE_DOIP,
            .instance = ECU_COMM_DOIP_1,
            .ctx = &ecu_config_doip_ctx[ECU_COMM_DOIP_1],
        },
        {
            .type = ECU_COMM_TYPE_USB,
            .instance = ECU_COMM_USB_1,
            .ctx = &ecu_config_usb_ctx[ECU_COMM_USB_1],
        },
#ifndef BOOTLOADER
        {
            .type = ECU_COMM_TYPE_TUNERSTUDIO,
            .instance = ECU_COMM_TUNERSTUDIO_1,
            .ctx = &ecu_config_tunerstudio_ctx[ECU_COMM_TUNERSTUDIO_1],
        },
#endif /* BOOTLOADER */
    },
};

static RAM_SECTION ecu_config_comm_t ecu_config_comm_ctx = {
    .config = &ecu_config_comm,
};

error_t ecu_comm_init(void)
{
  error_t err = E_OK;
  const ecu_config_comm_if_config_ctx_t *interface_config;
  const ecu_config_comm_config_ctx_t *comm_config;
  ecu_config_comm_if_instance_ctx_t *interface_ctx;
  ecu_config_comm_instance_ctx_t *comm_ctx;

  for(int i = 0; i < ECU_COMM_MAX; i++) {
    comm_config = &ecu_config_comm.comm[i];
    comm_ctx = &ecu_config_comm_ctx.comm[i];
    comm_ctx->initialized = false;

    BREAK_IF_ACTION(comm_config->type >= ECU_COMM_TYPE_MAX, err = E_FAULT);
    BREAK_IF_ACTION(comm_config->ctx == NULL, err = E_FAULT);

    interface_config = &ecu_config_comm.interfaces[comm_config->type];
    BREAK_IF_ACTION(comm_config->instance >= interface_config->instance_max, err = E_FAULT);
  }

  for(int i = 0; i < ITEMSOF(ecu_config_comm.interfaces); i++) {
    interface_config = &ecu_config_comm.interfaces[i];
    interface_ctx = &ecu_config_comm_ctx.interfaces[i];

    BREAK_IF_ACTION(interface_config->instance_max > ECU_COMM_INSTANCE_MAX, err = E_FAULT);
    interface_ctx->instance_first = ECU_COMM_MAX;
    for(int n = 0; n < ECU_COMM_MAX; n++) {
      comm_config = &ecu_config_comm.comm[n];
      if(comm_config->type == i) {
        BREAK_IF_ACTION(comm_config->instance != 0, err = E_FAULT);
        interface_ctx->instance_first = n;
        break;
      }
    }
    BREAK_IF(err != E_OK);
  }

  return err;
}

#ifdef BOOTLOADER
error_t ecu_comm_configure_defaults(void)
{
  static const ecu_comm_type_t order[] = {
      ECU_COMM_TYPE_CAN,
      ECU_COMM_TYPE_RS422,
      ECU_COMM_TYPE_USB,
      ECU_COMM_TYPE_ISOTP,
      ECU_COMM_TYPE_UDS,
      ECU_COMM_TYPE_DOIP,
      ECU_COMM_TYPE_ROUTER,
      ECU_COMM_TYPE_LWIPDRV,
  };
  const ecu_config_comm_if_config_ctx_t *interface;
  error_t err = E_OK;
  uint32_t started;

  for(uint32_t i = 0u; i < ITEMSOF(order); i++) {
    interface = &ecu_config_comm.interfaces[order[i]];
    BREAK_IF_ACTION(interface->configure_default == NULL, err = E_FAULT);

    for(ecu_comm_instance_t instance = 0u; instance < interface->instance_max; instance++) {
      started = HAL_GetTick();
      do {
        err = interface->configure_default(instance);
        if(err == E_AGAIN) {
          ecu_comm_loop_main();
          if((uint32_t)(HAL_GetTick() - started) >= 3000u) {
            err = E_TIMEOUT;
          }
        }
      } while(err == E_AGAIN);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);
  }

  return err;
}
#endif /* BOOTLOADER */

static void ecu_comm_loop(ecu_config_comm_loop_type_t loop_type)
{
  const ecu_config_comm_if_config_ctx_t *interface_config;
  const ecu_config_comm_config_ctx_t *comm_config;
  ecu_config_comm_instance_ctx_t *comm_ctx;
  ecu_comm_type_t if_type;

  switch(loop_type) {
    case ECU_COMM_LOOP_TYPE_COMM:
      for(int i = 0; i < ECU_COMM_MAX; i++) {
        comm_ctx = &ecu_config_comm_ctx.comm[i];
        comm_config = &ecu_config_comm.comm[i];
        if(comm_ctx->initialized == true) {
          if_type = comm_config->type;
          if(if_type < ECU_COMM_TYPE_MAX) {
            interface_config = &ecu_config_comm.interfaces[if_type];
            if(interface_config->loop_comm != NULL && comm_config->ctx != NULL) {
              interface_config->loop_comm(comm_config->ctx);
            }
          }
        }
      }
      break;
    case ECU_COMM_LOOP_TYPE_SLOW:
      for(int i = 0; i < ECU_COMM_MAX; i++) {
        comm_ctx = &ecu_config_comm_ctx.comm[i];
        comm_config = &ecu_config_comm.comm[i];
        if(comm_ctx->initialized == true) {
          if_type = comm_config->type;
          if(if_type < ECU_COMM_TYPE_MAX) {
            interface_config = &ecu_config_comm.interfaces[if_type];
            if(interface_config->loop_slow != NULL && comm_config->ctx != NULL) {
              interface_config->loop_slow(comm_config->ctx);
            }
          }
        }
      }
      break;
    case ECU_COMM_LOOP_TYPE_MAIN:
      for(int i = 0; i < ECU_COMM_MAX; i++) {
        comm_ctx = &ecu_config_comm_ctx.comm[i];
        comm_config = &ecu_config_comm.comm[i];
        if(comm_ctx->initialized == true) {
          if_type = comm_config->type;
          if(if_type < ECU_COMM_TYPE_MAX) {
            interface_config = &ecu_config_comm.interfaces[if_type];
            if(interface_config->loop_main != NULL && comm_config->ctx != NULL) {
              interface_config->loop_main(comm_config->ctx);
            }
          }
        }
      }
      break;
    default:
      break;
  }
}

void ecu_comm_loop_main(void)
{
  ecu_comm_loop(ECU_COMM_LOOP_TYPE_MAIN);
}

void ecu_comm_loop_slow(void)
{
  ecu_comm_loop(ECU_COMM_LOOP_TYPE_SLOW);
}

void ecu_comm_loop_comm(void)
{
  ecu_comm_loop(ECU_COMM_LOOP_TYPE_COMM);
}

error_t ecu_comm_get_comm_ctx(ecu_comm_type_t type, ecu_comm_instance_t instance, void **ctx)
{
  error_t err = E_FAULT;
  const ecu_config_comm_config_ctx_t *comm_config;

  if(ctx == NULL) {
    err = E_PARAM;
  } else {
    for(int i = 0; i < ECU_COMM_MAX; i++) {
      comm_config = &ecu_config_comm.comm[i];
      if(comm_config->type == type && comm_config->instance == instance) {
        *ctx = comm_config->ctx;
        err = E_OK;
        break;
      }
    }
  }

  return err;
}

error_t ecu_comm_set_comm_initialized(ecu_comm_type_t type, ecu_comm_instance_t instance, bool initialized)
{
  error_t err = E_FAULT;
  ecu_config_comm_instance_ctx_t *ctx;
  const ecu_config_comm_if_instance_ctx_t *interface;
  const ecu_config_comm_config_ctx_t *ctx_config;
  const ecu_config_comm_if_config_ctx_t *interface_config;

  do {
    BREAK_IF(type >= ECU_COMM_TYPE_MAX);
    interface_config = &ecu_config_comm.interfaces[type];
    interface = &ecu_config_comm_ctx.interfaces[type];
    BREAK_IF(instance >= interface_config->instance_max);
    BREAK_IF(interface->instance_first >= ECU_COMM_MAX);

    ctx = &ecu_config_comm_ctx.comm[interface->instance_first];
    ctx_config = &ecu_config_comm.comm[interface->instance_first];
    ctx = &ctx[instance];
    ctx_config = &ctx_config[instance];
    if(ctx_config->type == type && ctx_config->instance == instance) {
      ctx->initialized = initialized;
      err = E_OK;
    }
  } while(0);

  return err;
}

error_t ecu_comm_get_comm_initialized(ecu_comm_type_t type, ecu_comm_instance_t instance, bool *initialized)
{
  error_t err = E_FAULT;
  const ecu_config_comm_instance_ctx_t *ctx;
  const ecu_config_comm_if_instance_ctx_t *interface;
  const ecu_config_comm_config_ctx_t *ctx_config;
  const ecu_config_comm_if_config_ctx_t *interface_config;

  do {
    BREAK_IF(type >= ECU_COMM_TYPE_MAX);
    interface_config = &ecu_config_comm.interfaces[type];
    interface = &ecu_config_comm_ctx.interfaces[type];
    BREAK_IF(instance >= interface_config->instance_max);
    BREAK_IF(interface->instance_first >= ECU_COMM_MAX);

    ctx = &ecu_config_comm_ctx.comm[interface->instance_first];
    ctx_config = &ecu_config_comm.comm[interface->instance_first];
    ctx = &ctx[instance];
    ctx_config = &ctx_config[instance];
    if(ctx_config->type == type && ctx_config->instance == instance) {
      *initialized = ctx->initialized;
      err = E_OK;
    }
  } while(0);

  return err;
}

error_t ecu_comm_set_comm_enabled(ecu_comm_type_t type, ecu_comm_instance_t instance, bool enabled)
{
  error_t err = E_FAULT;
  ecu_config_comm_instance_ctx_t *ctx;
  const ecu_config_comm_if_instance_ctx_t *interface;
  const ecu_config_comm_config_ctx_t *ctx_config;
  const ecu_config_comm_if_config_ctx_t *interface_config;

  do {
    BREAK_IF(type >= ECU_COMM_TYPE_MAX);
    interface_config = &ecu_config_comm.interfaces[type];
    interface = &ecu_config_comm_ctx.interfaces[type];
    BREAK_IF(instance >= interface_config->instance_max);
    BREAK_IF(interface->instance_first >= ECU_COMM_MAX);

    ctx = &ecu_config_comm_ctx.comm[interface->instance_first];
    ctx_config = &ecu_config_comm.comm[interface->instance_first];
    ctx = &ctx[instance];
    ctx_config = &ctx_config[instance];
    if(ctx_config->type == type && ctx_config->instance == instance) {
      ctx->enabled = enabled;
      err = E_OK;
    }
  } while(0);

  return err;
}

error_t ecu_comm_get_comm_enabled(ecu_comm_type_t type, ecu_comm_instance_t instance, bool *enabled)
{
  error_t err = E_FAULT;
  const ecu_config_comm_instance_ctx_t *ctx;
  const ecu_config_comm_if_instance_ctx_t *interface;
  const ecu_config_comm_config_ctx_t *ctx_config;
  const ecu_config_comm_if_config_ctx_t *interface_config;

  do {
    BREAK_IF(type >= ECU_COMM_TYPE_MAX);
    interface_config = &ecu_config_comm.interfaces[type];
    interface = &ecu_config_comm_ctx.interfaces[type];
    BREAK_IF(instance >= interface_config->instance_max);
    BREAK_IF(interface->instance_first >= ECU_COMM_MAX);

    ctx = &ecu_config_comm_ctx.comm[interface->instance_first];
    ctx_config = &ecu_config_comm.comm[interface->instance_first];
    ctx = &ctx[instance];
    ctx_config = &ctx_config[instance];
    if(ctx_config->type == type && ctx_config->instance == instance) {
      *enabled = ctx->enabled;
      err = E_OK;
    }
  } while(0);

  return err;
}

error_t ecu_comm_get_can_ctx(ecu_comm_can_t instance, can_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_CAN, instance, (void**)ctx);
}

error_t ecu_comm_get_kwp_ctx(ecu_comm_kwp_t instance, kwp_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_KWP, instance, (void**)ctx);
}

error_t ecu_comm_get_isotp_ctx(ecu_comm_isotp_t instance, isotp_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_ISOTP, instance, (void**)ctx);
}

error_t ecu_comm_get_uds_ctx(ecu_comm_uds_t instance, uds_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_UDS, instance, (void**)ctx);
}

error_t ecu_comm_get_obd2_ctx(ecu_comm_obd2_t instance, obd2_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_OBD2, instance, (void**)ctx);
}

error_t ecu_comm_get_router_ctx(ecu_comm_router_t instance, router_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_ROUTER, instance, (void**)ctx);
}

error_t ecu_comm_get_signals_ctx(ecu_comm_signals_t instance, signals_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_SIGNALS, instance, (void**)ctx);
}

error_t ecu_comm_get_rs422_ctx(ecu_comm_rs422_t instance, rs422_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_RS422, instance, (void**)ctx);
}

error_t ecu_comm_get_lwipdrv_ctx(ecu_comm_lwipdrv_t instance, lwipdrv_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_LWIPDRV, instance, (void**)ctx);
}

error_t ecu_comm_get_doip_ctx(ecu_comm_doip_t instance, doip_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_DOIP, instance, (void**)ctx);
}

error_t ecu_comm_get_tunerstudio_ctx(ecu_comm_tunerstudio_t instance, tunerstudio_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_TUNERSTUDIO, instance, (void**)ctx);
}

error_t ecu_comm_get_usb_ctx(ecu_comm_usb_t instance, usb_ctx_t **ctx)
{
  return ecu_comm_get_comm_ctx(ECU_COMM_TYPE_USB, instance, (void**)ctx);
}

#endif /* ECU_COMM_LOCAL */
