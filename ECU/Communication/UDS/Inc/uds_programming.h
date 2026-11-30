/*
 * uds_programming.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef COMMUNICATION_UDS_INC_UDS_PROGRAMMING_H_
#define COMMUNICATION_UDS_INC_UDS_PROGRAMMING_H_

#include "uds_types.h"

#define UDS_PROGRAMMING_CM7_ADDRESS      0x08040000u
#define UDS_PROGRAMMING_CM4_ADDRESS      0x08100000u
#define UDS_PROGRAMMING_FLASH_END        0x08200000u
#define UDS_PROGRAMMING_WORD_SIZE        32u
#define UDS_PROGRAMMING_BLOCK_SIZE       512u
#define UDS_PROGRAMMING_ERASE_ROUTINE    0xFF00u
#define UDS_PROGRAMMING_OWNER_TIMEOUT    (5u * TIME_US_IN_S)

typedef struct {
    error_t (*invalidate)(void);
    error_t (*erase_start)(void);
    error_t (*erase_poll)(void);
    error_t (*write)(uint32_t address, const uint8_t *data, uint16_t length);
    error_t (*read)(uint32_t address, uint8_t *data, uint16_t length);
    error_t (*complete)(void);
}uds_programming_init_t;

/* All calls are serialized in the communication main loop.
 * Owner 0 is reserved; other values identify individual diagnostic connections.
 * The backend must make invalidate/complete persistent, and erase_poll must
 * return E_AGAIN until the whole application area has been erased.
 */
error_t uds_programming_init(const uds_programming_init_t *init);
void uds_programming_loop(void);
void uds_programming_touch(uint32_t owner);
uds_response_code_t uds_programming_request(uint32_t owner, const uint8_t *data, uint16_t length,
    uint8_t *response, uint16_t *response_length);
uds_response_code_t uds_programming_erase_result(uint32_t owner);
uds_response_code_t uds_programming_complete(uint32_t owner);

#endif /* COMMUNICATION_UDS_INC_UDS_PROGRAMMING_H_ */
