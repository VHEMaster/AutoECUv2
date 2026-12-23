/*
 * calcdata_air.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air.h"
#include "Air/calcdata_air_alpha.h"
#include "Air/calcdata_air_manifold.h"
#include "Air/calcdata_air_model.h"
#include "Air/calcdata_air_charge.h"
#include "Air/calcdata_air_bank_maf.h"
#include "Air/calcdata_air_total_maf.h"

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_AIR_CHILD_ALPHA] = calcdata_air_alpha_get_node,
    [CALCDATA_AIR_CHILD_MANIFOLD] = calcdata_air_manifold_get_node,
    [CALCDATA_AIR_CHILD_MODEL] = calcdata_air_model_get_node,
    [CALCDATA_AIR_CHILD_CHARGE] = calcdata_air_charge_get_node,
    [CALCDATA_AIR_CHILD_BANK_MAF] = calcdata_air_bank_maf_get_node,
    [CALCDATA_AIR_CHILD_TOTAL_MAF] = calcdata_air_total_maf_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_AIR,
    .children = children,
    .children_count = ITEMSOF(children)
};

error_t calcdata_air_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
