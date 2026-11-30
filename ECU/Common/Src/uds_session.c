/*
 * uds_session.c
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#include "uds_session.h"
#include "compiler.h"

#ifdef BOOTLOADER
static uint32_t uds_session_value = UDS_SESSION_PROGRAMMING;
#else
static SHARED_SECTION_EX("uds_session") ALIGNED_CACHE uint32_t uds_session_value;
#endif /* BOOTLOADER */

uds_session_type_t uds_session_get(void)
{
  uint32_t session = ATOMIC_LOAD(uds_session_value);

  return session == 0u ? UDS_SESSION_DEFAULT : (uds_session_type_t)session;
}

void uds_session_set(uds_session_type_t session)
{
  ATOMIC_STORE(uds_session_value, (uint32_t)session);
}
