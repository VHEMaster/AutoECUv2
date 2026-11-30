/*
 * config_comm_core.h
 *
 *  Created on: Nov 30, 2026
 *      Author: VHEMaster
 */

#ifndef CONFIG_COMMUNICATION_INC_CONFIG_COMM_CORE_H_
#define CONFIG_COMMUNICATION_INC_CONFIG_COMM_CORE_H_

#if defined(CORE_CM4) || defined(BOOTLOADER)
#define ECU_COMM_LOCAL
#endif /* CORE_CM4 || BOOTLOADER */

#if defined(CORE_CM7) && !defined(BOOTLOADER)
#define ECU_COMM_RPC_CALLER
#endif /* CORE_CM7 && !BOOTLOADER */

#endif /* CONFIG_COMMUNICATION_INC_CONFIG_COMM_CORE_H_ */
