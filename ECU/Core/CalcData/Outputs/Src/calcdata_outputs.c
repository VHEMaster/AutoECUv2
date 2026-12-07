/*
 * calcdata_outputs.c
 *
 *  Created on: Jun 8, 2025
 *      Author: VHEMaster
 */

#include "calcdata_outputs.h"
#include "calcdata_proc.h"
#include "config_global.h"

#include "calcdata_outputs_ignition.h"
#include "calcdata_outputs_injection.h"
#include "calcdata_outputs_knockwindow.h"
#include "calcdata_outputs_stepper.h"
#include "calcdata_outputs_etc.h"
#include "calcdata_outputs_tps.h"

void core_calcdata_outputs_process(ecu_core_ctx_t *ctx, ecu_core_calcdata_outputs_stage_t stage)
{
  const ecu_config_calcdata_processing_flags_t *processing = &ctx->calibration->calcdata.processing_flags;

  switch(stage) {
    case CORE_CALCDATA_OUTPUTS_STAGE_1:
      if(!processing->disable_air) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IAT_ALPHA_BLENDING, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }

      if(!processing->disable_ignition) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_IGNITION_ADVANCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
      if(!processing->disable_injection) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_INJECTION_PHASE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }

      if(!processing->disable_startup) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_POS_INJ_INFLUENCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_LARGE_INJ_CHARGE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_SMALL_INJ_CHARGE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_RUNUP_INJ_DURATION, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_RUNUP_IGN_DURATION, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_RUNUP_IGN_ADVANCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_COLD_INJ_CORR, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_COLD_INJ_TIME, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STARTUP_ECON_BYPASS_TIME, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }

      if(!processing->disable_injection) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_WARMUP_IDLE_INJ_CORR, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }

      if(!processing->disable_idle) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_L, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_H, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_TARGET_RPM, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_TARGET_IGNITION_ADVANCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_TARGET_MASS_AIR_FLOW, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_INITIAL_IGNITION_ADVANCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_TPS_IGNITION_CTRL, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);

        if(ctx->calibration->calcdata.setup.idle.use_reg_pid_rpm) {
          switch(ctx->calibration->calcdata.setup.idle.regulator_mode) {
            case CALCDATA_IDLE_REGULATOR_STEPPER:
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_P, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_I, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_RPM_D, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              break;
            case CALCDATA_IDLE_REGULATOR_ETC:
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_P, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_I, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_RPM_D, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              break;
            default:
              break;
          }
        }
        if(ctx->calibration->calcdata.setup.idle.use_reg_pid_maf) {
          switch(ctx->calibration->calcdata.setup.idle.regulator_mode) {
            case CALCDATA_IDLE_REGULATOR_STEPPER:
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_P, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_I, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_STEPPER_PID_MAF_D, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              break;
            case CALCDATA_IDLE_REGULATOR_ETC:
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_P, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_I, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_REG_ETC_PID_MAF_D, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
              break;
            default:
              break;
          }
        }

        if(ctx->calibration->calcdata.setup.idle.use_ign_pid_rpm) {
          (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_P, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
          (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_I, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
          (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IDLE_IGN_ADV_PID_RPM_D, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        }
      }

      if(!processing->disable_stepper) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STEPPER_IDLEVALVE_RUNDOWN_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STEPPER_IDLEVALVE_STARTUP_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STEPPER_IDLEVALVE_IDLE_TARGET_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_STEPPER_IDLEVALVE_RUNUP_MOVE_TIME, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
      if(!processing->disable_etc) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_STOPPED_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_RUNDOWN_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_STARTUP_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_IDLE_TARGET_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_RUNNING_POS, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_RUNUP_MOVE_TIME, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
      (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_ETC_APS_IGNITION_CTRL, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);

      break;
    case CORE_CALCDATA_OUTPUTS_STAGE_2:
      if(!processing->disable_air) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
      break;
    case CORE_CALCDATA_OUTPUTS_STAGE_3:
      if(!processing->disable_ignition) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_IGNITION_ADVANCE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
      if(!processing->disable_injection) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_AIR_TO_FUEL_RATIO, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_INJECTION_PHASE, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }

      if(!processing->disable_knockwindow) {
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_KNOCK_WINDOW_START, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
        (void)core_calcdata_proc_calc_output(ctx, CALCDATA_OUTPUT_KNOCK_WINDOW_END, CALCDATA_OUTPUT_VARIANTED_ITEM_MAX, NULL);
      }
            break;
    case CORE_CALCDATA_OUTPUTS_STAGE_4:
      if(!processing->disable_stepper) {
        calcdata_outputs_stepper(ctx);
      }
      if(!processing->disable_etc) {
        calcdata_outputs_etc(ctx);
      }
      if(!processing->disable_idle) {
        calcdata_outputs_tps(ctx);
      }

      if(!processing->disable_ignition) {
        calcdata_outputs_ignition(ctx);
      }
      if(!processing->disable_injection) {
        calcdata_outputs_injection(ctx);
      }
      if(!processing->disable_knockwindow) {
        calcdata_outputs_knockwindow(ctx);
      }
      break;
    default:
      break;
  }
}
