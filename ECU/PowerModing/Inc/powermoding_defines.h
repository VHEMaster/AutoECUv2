/*
 * powermoding_defines.h
 *
 *  Created on: 6 дек. 2026 г.
 *      Author: VHEMaster
 */

#ifndef POWERMODING_INC_POWERMODING_DEFINES_H_
#define POWERMODING_INC_POWERMODING_DEFINES_H_

#include "compiler.h"
#include "powermoding.h"
#include "powermoding_types.h"

#define POWERMODING_FUNCS_DEFINITIONS(user, index) \
  { \
    .request = POWERMODING_FUNCS_DEFINITION(user, index, request), \
    .reset = POWERMODING_FUNCS_DEFINITION(user, index, reset), \
    .mode_get = POWERMODING_FUNCS_DEFINITION(user, index, mode_get), \
  }

#define POWERMODING_FUNCS_DEFINITION(user, index, func) ecu_powermoding_##user##_##index##_##func##_cb

#define POWERMODING_FUNCS_DEFINE(attribute, user, index)  \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, request)(ecu_powermoding_request_t request) \
  { \
    return powermoding_user_request(user + index, request); \
  } \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, reset)(void) \
  { \
    return powermoding_user_reset(user + index); \
  } \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, mode_get)(ecu_powermoding_mode_t *p_mode) \
  { \
    return powermoding_mode_get(p_mode); \
  }

#define POWERMODING_FUNCS_DEFINE_CRITICAL(attribute, user, index)  \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, request)(ecu_powermoding_request_t request) \
  { \
    error_t err; \
    uint32_t prim = EnterCritical(); \
    err = powermoding_user_request(user + index, request); \
    ExitCritical(prim); \
    return err; \
  } \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, reset)(void) \
  { \
    error_t err; \
    uint32_t prim = EnterCritical(); \
    err = powermoding_user_reset(user + index); \
    ExitCritical(prim); \
    return err; \
  } \
  attribute error_t POWERMODING_FUNCS_DEFINITION(user, index, mode_get)(ecu_powermoding_mode_t *p_mode) \
  { \
    error_t err; \
    uint32_t prim = EnterCritical(); \
    err = powermoding_mode_get(p_mode); \
    ExitCritical(prim); \
    return err; \
  }

#endif /* POWERMODING_INC_POWERMODING_DEFINES_H_ */
