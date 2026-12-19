/*
 * calcdata_outputs.c
 *
 *  Created on: Jun 8, 2025
 *      Author: VHEMaster
 */

#include "calcdata_outputs.h"

#include "calcdata_outputs_ignition.h"
#include "calcdata_outputs_injection.h"
#include "calcdata_outputs_knockwindow.h"
#include "calcdata_outputs_stepper.h"
#include "calcdata_outputs_etc.h"
#include "calcdata_outputs_tps.h"

void core_calcdata_outputs_process(ecu_core_ctx_t *ctx, ecu_core_calcdata_node_t node)
{
  switch(node) {
    case CALCDATA_NODE_STEPPER:
      calcdata_outputs_stepper(ctx);
      break;
    case CALCDATA_NODE_ETC:
      calcdata_outputs_etc(ctx);
      break;
    case CALCDATA_NODE_TPS:
      calcdata_outputs_tps(ctx);
      break;
    case CALCDATA_NODE_IGNITION:
      calcdata_outputs_ignition(ctx);
      break;
    case CALCDATA_NODE_INJECTION:
      calcdata_outputs_injection(ctx);
      break;
    case CALCDATA_NODE_KNOCKWINDOW:
      calcdata_outputs_knockwindow(ctx);
      break;
    default:
      break;
  }
}
