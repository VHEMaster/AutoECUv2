/*
 * config_ipc_buffer_writer.c
 *
 *  Created on: 8 нояб. 2026 г.
 *      Author: VHEMaster
 */

#include "config_ipc_buffer_writer.h"
#include "config_ipc_buffer.h"
#include "compiler.h"

#ifdef CORE_CM7
#define IPC_BUFFER_WRITER_HEADER_SECTION        SHARED_SECTION_EX("buffer_cm7_to_cm4_headers")
#define IPC_BUFFER_WRITER_DESCRIPTORS_SECTION   SHARED_SECTION_EX("buffer_cm7_to_cm4_descriptors")
#define IPC_BUFFER_WRITER_BUFFER_SECTION        SHARED_SECTION_EX("buffer_cm7_to_cm4_buffers")
#endif /* CORE_CM7 */

#ifdef CORE_CM4
#define IPC_BUFFER_WRITER_HEADER_SECTION        SHARED_SECTION_EX("buffer_cm4_to_cm7_headers")
#define IPC_BUFFER_WRITER_DESCRIPTORS_SECTION   SHARED_SECTION_EX("buffer_cm4_to_cm7_descriptors")
#define IPC_BUFFER_WRITER_BUFFER_SECTION        SHARED_SECTION_EX("buffer_cm4_to_cm7_buffers")
#endif /* CORE_CM4 */

static IPC_BUFFER_WRITER_HEADER_SECTION
ipc_buffer_header_ctx_t ecu_config_buffer_writer_headers[ECU_IPC_BUFFER_WRITER_MAX];

#ifdef CORE_CM7
static IPC_BUFFER_WRITER_DESCRIPTORS_SECTION
ecu_ipc_buffer_cm7_to_cm4_descriptors_t ecu_config_buffer_writer_descriptors;

static IPC_BUFFER_WRITER_BUFFER_SECTION
ecu_ipc_buffer_cm7_to_cm4_buffers_t ecu_config_buffer_writer_buffers;
#endif /* CORE_CM7 */

#ifdef CORE_CM4
static IPC_BUFFER_WRITER_DESCRIPTORS_SECTION
ecu_ipc_buffer_cm4_to_cm7_descriptors_t ecu_config_buffer_writer_descriptors;

static IPC_BUFFER_WRITER_BUFFER_SECTION
ecu_ipc_buffer_cm4_to_cm7_buffers_t ecu_config_buffer_writer_buffers;
#endif /* CORE_CM4 */

typedef struct {
    struct {
        ecu_ipc_buffer_writer_t instance;
        uint32_t itemsize;
        uint32_t itemscount;
        uint32_t descriptorscount;
        ipc_buffer_header_ctx_t *header;
        ipc_buffer_descriptor_t *descriptors;
        void *buffer;
    }init;
    ipc_buffer_writer_ctx_t *ctx;
}ecu_ipc_buffer_writer_ctx_t;

static RAM_SECTION ecu_ipc_buffer_writer_ctx_t ecu_ipc_buffer_writer_ctx[ECU_IPC_BUFFER_WRITER_MAX] = {
    [ECU_IPC_BUFFER_WRITER_1] = {
      .init = {
          .instance = ECU_IPC_BUFFER_WRITER_1,
          .itemsize = sizeof(ecu_config_buffer_writer_buffers.buffer_1[0]),
          .itemscount = ITEMSOF(ecu_config_buffer_writer_buffers.buffer_1),
          .descriptorscount = ITEMSOF(ecu_config_buffer_writer_descriptors.descriptors_1),
          .header = &ecu_config_buffer_writer_headers[ECU_IPC_BUFFER_WRITER_1],
          .descriptors = ecu_config_buffer_writer_descriptors.descriptors_1,
          .buffer = ecu_config_buffer_writer_buffers.buffer_1,
      },
    },
    [ECU_IPC_BUFFER_WRITER_2] = {
      .init = {
          .instance = ECU_IPC_BUFFER_WRITER_2,
          .itemsize = sizeof(ecu_config_buffer_writer_buffers.buffer_2[0]),
          .itemscount = ITEMSOF(ecu_config_buffer_writer_buffers.buffer_2),
          .descriptorscount = ITEMSOF(ecu_config_buffer_writer_descriptors.descriptors_2),
          .header = &ecu_config_buffer_writer_headers[ECU_IPC_BUFFER_WRITER_2],
          .descriptors = ecu_config_buffer_writer_descriptors.descriptors_2,
          .buffer = ecu_config_buffer_writer_buffers.buffer_2,
      },
    },
};

error_t ecu_ipc_buffer_writer_init(ecu_ipc_buffer_writer_t instance, ipc_buffer_writer_ctx_t *ctx)
{
  error_t err = E_OK;
  ecu_ipc_buffer_writer_ctx_t *ipc_ctx;

  do {
    BREAK_IF_ACTION(instance >= ECU_IPC_BUFFER_WRITER_MAX || ctx == NULL, err = E_PARAM);

    ipc_ctx = &ecu_ipc_buffer_writer_ctx[instance];
    ipc_ctx->ctx = ctx;

    err = ipc_buffer_writer_init(ipc_ctx->ctx, ipc_ctx->init.itemsize,
        ipc_ctx->init.itemscount, ipc_ctx->init.descriptorscount,
        ipc_ctx->init.header, ipc_ctx->init.descriptors, ipc_ctx->init.buffer);
    BREAK_IF(err != E_OK);

  } while(0);

  return err;
}
