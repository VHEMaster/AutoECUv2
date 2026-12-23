/*
 * calcdata_injection.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection.h"
#include "Injection/calcdata_injection_counter.h"
#include "Injection/calcdata_injection_startup.h"
#include "Injection/calcdata_injection_base.h"
#include "Injection/calcdata_injection_afterstart.h"
#include "Injection/calcdata_injection_warmup.h"
#include "Injection/calcdata_injection_mass.h"
#include "Injection/calcdata_injection_phase.h"
#include "Injection/calcdata_injection_allowed.h"
#include "Injection/calcdata_injection_write.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_INJECTION_CHILD_COUNTER] = calcdata_injection_counter_get_node,
    [CALCDATA_INJECTION_CHILD_STARTUP] = calcdata_injection_startup_get_node,
    [CALCDATA_INJECTION_CHILD_BASE] = calcdata_injection_base_get_node,
    [CALCDATA_INJECTION_CHILD_AFTERSTART] = calcdata_injection_afterstart_get_node,
    [CALCDATA_INJECTION_CHILD_WARMUP] = calcdata_injection_warmup_get_node,
    [CALCDATA_INJECTION_CHILD_MASS] = calcdata_injection_mass_get_node,
    [CALCDATA_INJECTION_CHILD_PHASE] = calcdata_injection_phase_get_node,
    [CALCDATA_INJECTION_CHILD_ALLOWED] = calcdata_injection_allowed_get_node,
    [CALCDATA_INJECTION_CHILD_WRITE] = calcdata_injection_write_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_INJECTION,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_injection_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
