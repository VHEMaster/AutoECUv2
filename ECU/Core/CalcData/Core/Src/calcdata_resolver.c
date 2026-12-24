/*
 * calcdata_resolver.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_resolver.h"
#include "config_global.h"

static error_t calcdata_resolve_io(const ecu_config_engine_calibration_t *cal, ecu_bank_t bank,
    const ecu_core_calcdata_io_ref_t *io, ecu_config_parameter_id_t *id)
{
  error_t err = E_OK;
  uint32_t instance = ECU_ENTITY_INSTANCE_MAX;

  do {
    BREAK_IF_ACTION(io->parameter > UINT16_MAX, err = E_PARAM);
    BREAK_IF_ACTION(io->read_write >= ECU_COMMON_READ_WRITE_MAX, err = E_PARAM);
    BREAK_IF_ACTION(io->instance_mode > CALCDATA_INSTANCE_CURRENT_BANK, err = E_PARAM);
    if(io->instance_mode == CALCDATA_INSTANCE_FIXED) {
      bank = io->instance;
    }

    switch(io->role) {
      case CALCDATA_IO_ROLE_APS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_APS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_aps[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_APS_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_APS;
        break;
      case CALCDATA_IO_ROLE_CKP:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_CKP_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_ckp[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_CKP_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_CKP;
        break;
      case CALCDATA_IO_ROLE_ECT:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_ECT_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_ect[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_TEMPERATURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
        break;
      case CALCDATA_IO_ROLE_OPS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_OPS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_ops[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_PRESSURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
        break;
      case CALCDATA_IO_ROLE_OTS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_OTS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_ots[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_TEMPERATURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
        break;
      case CALCDATA_IO_ROLE_VSS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_VSS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_vss[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_VSS_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_VSS;
        break;
      case CALCDATA_IO_ROLE_BPS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_BPS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.sensor_bps[io->slot];
        BREAK_IF_ACTION(instance >= ECU_SENSOR_PRESSURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
        break;
      case CALCDATA_IO_ROLE_CMP:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_CMP_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_cmp[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_CMP_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_cmp[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_CMP_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_CMP;
        break;
      case CALCDATA_IO_ROLE_EGT:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_EGT_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_egt[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_EGT_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_egt[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_EGT_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_EGT;
        break;
      case CALCDATA_IO_ROLE_IAT:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_IAT_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_iat[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_TEMPERATURE_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_iat[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_TEMPERATURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
        break;
      case CALCDATA_IO_ROLE_MAF:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_MAF_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_maf[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_MAF_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_maf[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_MAF_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_MAF;
        break;
      case CALCDATA_IO_ROLE_MAP:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_MAP_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_map[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_PRESSURE_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_map[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_PRESSURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
        break;
      case CALCDATA_IO_ROLE_TPS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_TPS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_tps[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_TPS_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_tps[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_TPS_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_TPS;
        break;
      case CALCDATA_IO_ROLE_FPS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_FPS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_fps[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_PRESSURE_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_fps[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_PRESSURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
        break;
      case CALCDATA_IO_ROLE_FTS:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_FTS_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.sensor_fts[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_SENSOR_TEMPERATURE_MAX) {
          instance = cal->io.banked.banks[bank].common.sensor_fts[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_SENSOR_TEMPERATURE_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
        id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
        break;
      case CALCDATA_IO_ROLE_STEPPER:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_STEPPER_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.device_stepper[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_DEVICE_STEPPER_MAX) {
          instance = cal->io.banked.banks[bank].common.device_stepper[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_DEVICE_STEPPER_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_DEVICE;
        id->bitfield.type = ECU_DEVICE_TYPE_STEPPER;
        break;
      case CALCDATA_IO_ROLE_WBO2:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_WBO2_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.device_wbo2[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_DEVICE_WBO2_MAX) {
          instance = cal->io.banked.banks[bank].common.device_wbo2[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_DEVICE_WBO2_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_DEVICE;
        id->bitfield.type = ECU_DEVICE_TYPE_WBO2;
        break;
      case CALCDATA_IO_ROLE_COOLINGFAN:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_COOLINGFAN_MAX, err = E_PARAM);
        instance = cal->io.banked.global.module_coolingfan[io->slot];
        BREAK_IF_ACTION(instance >= ECU_MODULE_COOLINGFAN_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
        id->bitfield.type = ECU_MODULE_TYPE_COOLINGFAN;
        break;
      case CALCDATA_IO_ROLE_IGNPOWER:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_IGNPOWER_MAX, err = E_PARAM);
        instance = cal->io.banked.global.module_ignpower[io->slot];
        BREAK_IF_ACTION(instance >= ECU_MODULE_IGNPOWER_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
        id->bitfield.type = ECU_MODULE_TYPE_IGNPOWER;
        break;
      case CALCDATA_IO_ROLE_ETC:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_ETC_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.module_etc[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_MODULE_ETC_MAX) {
          instance = cal->io.banked.banks[bank].common.module_etc[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_MODULE_ETC_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
        id->bitfield.type = ECU_MODULE_TYPE_ETC;
        break;
      case CALCDATA_IO_ROLE_VVT:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_VVT_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.module_vvt[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_MODULE_VVT_MAX) {
          instance = cal->io.banked.banks[bank].common.module_vvt[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_MODULE_VVT_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
        id->bitfield.type = ECU_MODULE_TYPE_VVT;
        break;
      case CALCDATA_IO_ROLE_WGCV:
        BREAK_IF_ACTION(io->slot >= ECU_CONFIG_IO_WGCV_MAX, err = E_PARAM);
        instance = cal->io.banked.global.common.module_wgcv[io->slot];
        BREAK_IF_ACTION(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, err = E_PARAM);
        if(instance >= ECU_MODULE_WGCV_MAX) {
          instance = cal->io.banked.banks[bank].common.module_wgcv[io->slot];
        }
        BREAK_IF_ACTION(instance >= ECU_MODULE_WGCV_MAX, err = E_NOTRDY);
        id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
        id->bitfield.type = ECU_MODULE_TYPE_WGCV;
        break;
      default:
        err = E_PARAM;
        break;
    }
    BREAK_IF(err != E_OK);

    BREAK_IF_ACTION(instance >= ECU_ENTITY_INSTANCE_MAX, err = E_PARAM);
    id->bitfield.instance = instance;
    id->bitfield.parameter = io->parameter;
    id->bitfield.read_write = io->read_write;

  } while(0);

  return err;
}

error_t calcdata_resolve(const ecu_core_ctx_t *ctx, ecu_bank_t bank, ecu_cylinder_t cylinder,
    const ecu_core_calcdata_parameter_ref_t *ref, ecu_core_calcdata_binding_t *binding)
{
  ecu_config_parameter_id_t id = {0};
  ecu_core_runtime_value_ctx_t *value;
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || ref == NULL || binding == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->calibration == NULL, err = E_NOTRDY);

    id.bitfield.entity = ECU_COMMON_ENTITY_CALCDATA;
    id.bitfield.read_write = ECU_COMMON_READ;

    switch(ref->address) {
      case CALCDATA_ADDRESS_DIRECT:
        id = ref->direct;
        id.bitfield.supported = false;
        break;
      case CALCDATA_ADDRESS_GLOBAL:
        BREAK_IF_ACTION(ref->global >= ECU_CALCDATA_GLOBAL_READ_PARAM_MAX, err = E_PARAM);

        id.bitfield.type = ECU_CALCDATA_TYPE_GLOBAL;
        id.bitfield.parameter = ref->global;
        break;
      case CALCDATA_ADDRESS_BANK:
        BREAK_IF_ACTION(ref->bank.instance_mode > CALCDATA_INSTANCE_CURRENT_BANK, err = E_PARAM);
        BREAK_IF_ACTION(ref->bank.parameter >= ECU_CALCDATA_BANK_READ_PARAM_MAX, err = E_PARAM);

        if(ref->bank.instance_mode == CALCDATA_INSTANCE_FIXED) {
          bank = ref->bank.instance;
        }
        BREAK_IF_ACTION(bank >= ECU_BANK_MAX, err = E_PARAM);

        id.bitfield.type = ECU_CALCDATA_TYPE_BANK;
        id.bitfield.instance = bank;
        id.bitfield.parameter = ref->bank.parameter;
        break;
      case CALCDATA_ADDRESS_IO:
        err = calcdata_resolve_io(ctx->calibration, bank, &ref->io, &id);
        break;
      case CALCDATA_ADDRESS_CYLINDER:
        if(ref->cylinder.instance_mode == CALCDATA_INSTANCE_FIXED) {
          cylinder = ref->cylinder.instance;
        } else {
          BREAK_IF_ACTION(ref->cylinder.instance_mode != CALCDATA_INSTANCE_CURRENT_CYLINDER, err = E_PARAM);
        }
        BREAK_IF_ACTION(cylinder >= ctx->calibration->cylinders.cylinders_count, err = E_PARAM);
        BREAK_IF_ACTION(ref->cylinder.parameter >= ECU_CALCDATA_CYLINDER_READ_PARAM_MAX, err = E_PARAM);
        id.bitfield.type = ECU_CALCDATA_TYPE_CYLINDER;
        id.bitfield.instance = cylinder;
        id.bitfield.parameter = ref->cylinder.parameter;
        break;
      default:
        err = E_PARAM;
        break;
    }

    BREAK_IF(err != E_OK);

    if(id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA && id.bitfield.type == ECU_CALCDATA_TYPE_CYLINDER) {
      BREAK_IF_ACTION(id.bitfield.instance >= ctx->calibration->cylinders.cylinders_count, err = E_PARAM);
    }
    if(id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA && id.bitfield.type == ECU_CALCDATA_TYPE_BANK) {
      BREAK_IF_ACTION(id.bitfield.instance >= ctx->calibration->cylinders.banks_count, err = E_PARAM);
    }

    binding->id = id;

    err = ecu_config_common_get_parameter_ptr_by_id(id, &value);
    BREAK_IF(err != E_OK);

    binding->value = value;

  } while(0);

  return err;
}
