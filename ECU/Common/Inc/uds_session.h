/*
 * uds_session.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_UDS_SESSION_H_
#define COMMON_INC_UDS_SESSION_H_

typedef enum
{
  UDS_SESSION_DEFAULT                         = 0x01,  // Default diagnostic session
  UDS_SESSION_PROGRAMMING                     = 0x02,  // Programming session
  UDS_SESSION_EXTENDED_DIAGNOSTIC             = 0x03,  // Extended diagnostic session
  UDS_SESSION_SUPPLIER_SPECIFIC_START         = 0x40,
  UDS_SESSION_SUPPLIER_SPECIFIC_END           = 0x5F,
  UDS_SESSION_MANUFACTURER_SPECIFIC_START     = 0x60,
  UDS_SESSION_MANUFACTURER_SPECIFIC_END       = 0x7F,
  UDS_SESSION_DEVELOPER_SPECIFIC_START        = 0x80,
  UDS_SESSION_DEVELOPER_SPECIFIC_END          = 0xFF
}uds_session_type_t;

uds_session_type_t uds_session_get(void);
void uds_session_set(uds_session_type_t session);

#endif /* COMMON_INC_UDS_SESSION_H_ */
