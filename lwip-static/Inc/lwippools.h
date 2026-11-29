/*
 * lwippools.h
 *
 *  Created on: 17 нояб. 2026 г.
 *      Author: VHEMaster
 *
 * Fixed-size malloc pools for CM4 PPPoS + Raw TCP (lwIP 2.2.1).
 *
 * Current configuration:
 *   NO_SYS = 1, PPP_SUPPORT = 1, PPP_SERVER = 1
 *   TCP_MSS = 440, TCP_SND_BUF = 880
 *   MEMP_NUM_TCP_PCB = 16, MEMP_NUM_TCP_SEG = 16
 *   PBUF_POOL_BUFSIZE = 496, PBUF_POOL_SIZE = 8
 *
 * PBUF_RAM allocations include the pbuf header and the payload.
 * With 32-bit pointers and 4-byte alignment, struct pbuf is 16 bytes.
 * A full TCP segment needs 16 + ALIGN(54) + 440 = 512 bytes.
 * A PPPoS TX pbuf needs 16 + 496 = 512 bytes.
 * The malloc pool helper is added separately by LWIP_MALLOC_MEMPOOL.
 * Keep the 2048-byte fallback for larger ICMP and PPP control allocations:
 * limiting the local IP MTU does not bound every PBUF_RAM allocation.
 * PBUF_POOL and protocol PCB objects remain in their own static memp pools.
 *
 * This file must NOT use an include guard: lwIP includes it more than once
 * to generate memory pool declarations, definitions and metadata.
 */

LWIP_MALLOC_MEMPOOL_START

LWIP_MALLOC_MEMPOOL(8, 128)
LWIP_MALLOC_MEMPOOL(8, 256)
LWIP_MALLOC_MEMPOOL(8, 512)
LWIP_MALLOC_MEMPOOL(1, 2048)

LWIP_MALLOC_MEMPOOL_END
