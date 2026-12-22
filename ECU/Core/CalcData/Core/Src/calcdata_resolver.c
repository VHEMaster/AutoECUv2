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
  uint32_t instance;

  RETURN_IF(io->parameter > UINT16_MAX, E_PARAM);
  RETURN_IF(io->read_write >= ECU_COMMON_READ_WRITE_MAX, E_PARAM);
  RETURN_IF(io->instance_mode > CALCDATA_INSTANCE_CURRENT_BANK, E_PARAM);
  if(io->instance_mode == CALCDATA_INSTANCE_FIXED) {
    bank = io->instance;
  }

  switch(io->role) {
    case CALCDATA_IO_ROLE_APS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_APS_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_aps[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_APS_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_APS;
      break;
    case CALCDATA_IO_ROLE_CKP:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_CKP_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_ckp[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_CKP_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_CKP;
      break;
    case CALCDATA_IO_ROLE_ECT:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_ECT_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_ect[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_TEMPERATURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
      break;
    case CALCDATA_IO_ROLE_OPS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_OPS_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_ops[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_PRESSURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
      break;
    case CALCDATA_IO_ROLE_OTS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_OTS_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_ots[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_TEMPERATURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
      break;
    case CALCDATA_IO_ROLE_VSS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_VSS_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_vss[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_VSS_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_VSS;
      break;
    case CALCDATA_IO_ROLE_BPS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_BPS_MAX, E_PARAM);
      instance = cal->io.banked.global.sensor_bps[io->slot];
      RETURN_IF(instance >= ECU_SENSOR_PRESSURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
      break;
    case CALCDATA_IO_ROLE_CMP:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_CMP_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_cmp[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_CMP_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_cmp[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_CMP_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_CMP;
      break;
    case CALCDATA_IO_ROLE_EGT:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_EGT_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_egt[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_EGT_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_egt[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_EGT_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_EGT;
      break;
    case CALCDATA_IO_ROLE_IAT:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_IAT_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_iat[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_TEMPERATURE_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_iat[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_TEMPERATURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
      break;
    case CALCDATA_IO_ROLE_MAF:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_MAF_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_maf[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_MAF_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_maf[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_MAF_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_MAF;
      break;
    case CALCDATA_IO_ROLE_MAP:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_MAP_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_map[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_PRESSURE_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_map[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_PRESSURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
      break;
    case CALCDATA_IO_ROLE_TPS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_TPS_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_tps[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_TPS_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_tps[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_TPS_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_TPS;
      break;
    case CALCDATA_IO_ROLE_FPS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_FPS_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_fps[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_PRESSURE_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_fps[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_PRESSURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_PRESSURE;
      break;
    case CALCDATA_IO_ROLE_FTS:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_FTS_MAX, E_PARAM);
      instance = cal->io.banked.global.common.sensor_fts[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_SENSOR_TEMPERATURE_MAX) {
        instance = cal->io.banked.banks[bank].common.sensor_fts[io->slot];
      }
      RETURN_IF(instance >= ECU_SENSOR_TEMPERATURE_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_SENSOR;
      id->bitfield.type = ECU_SENSOR_TYPE_TEMPERATURE;
      break;
    case CALCDATA_IO_ROLE_STEPPER:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_STEPPER_MAX, E_PARAM);
      instance = cal->io.banked.global.common.device_stepper[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_DEVICE_STEPPER_MAX) {
        instance = cal->io.banked.banks[bank].common.device_stepper[io->slot];
      }
      RETURN_IF(instance >= ECU_DEVICE_STEPPER_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_DEVICE;
      id->bitfield.type = ECU_DEVICE_TYPE_STEPPER;
      break;
    case CALCDATA_IO_ROLE_WBO2:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_WBO2_MAX, E_PARAM);
      instance = cal->io.banked.global.common.device_wbo2[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_DEVICE_WBO2_MAX) {
        instance = cal->io.banked.banks[bank].common.device_wbo2[io->slot];
      }
      RETURN_IF(instance >= ECU_DEVICE_WBO2_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_DEVICE;
      id->bitfield.type = ECU_DEVICE_TYPE_WBO2;
      break;
    case CALCDATA_IO_ROLE_COOLINGFAN:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_COOLINGFAN_MAX, E_PARAM);
      instance = cal->io.banked.global.module_coolingfan[io->slot];
      RETURN_IF(instance >= ECU_MODULE_COOLINGFAN_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
      id->bitfield.type = ECU_MODULE_TYPE_COOLINGFAN;
      break;
    case CALCDATA_IO_ROLE_IGNPOWER:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_IGNPOWER_MAX, E_PARAM);
      instance = cal->io.banked.global.module_ignpower[io->slot];
      RETURN_IF(instance >= ECU_MODULE_IGNPOWER_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
      id->bitfield.type = ECU_MODULE_TYPE_IGNPOWER;
      break;
    case CALCDATA_IO_ROLE_ETC:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_ETC_MAX, E_PARAM);
      instance = cal->io.banked.global.common.module_etc[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_MODULE_ETC_MAX) {
        instance = cal->io.banked.banks[bank].common.module_etc[io->slot];
      }
      RETURN_IF(instance >= ECU_MODULE_ETC_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
      id->bitfield.type = ECU_MODULE_TYPE_ETC;
      break;
    case CALCDATA_IO_ROLE_VVT:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_VVT_MAX, E_PARAM);
      instance = cal->io.banked.global.common.module_vvt[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_MODULE_VVT_MAX) {
        instance = cal->io.banked.banks[bank].common.module_vvt[io->slot];
      }
      RETURN_IF(instance >= ECU_MODULE_VVT_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
      id->bitfield.type = ECU_MODULE_TYPE_VVT;
      break;
    case CALCDATA_IO_ROLE_WGCV:
      RETURN_IF(io->slot >= ECU_CONFIG_IO_WGCV_MAX, E_PARAM);
      instance = cal->io.banked.global.common.module_wgcv[io->slot];
      RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
      if(instance >= ECU_MODULE_WGCV_MAX) {
        instance = cal->io.banked.banks[bank].common.module_wgcv[io->slot];
      }
      RETURN_IF(instance >= ECU_MODULE_WGCV_MAX, E_NOTRDY);
      id->bitfield.entity = ECU_COMMON_ENTITY_MODULE;
      id->bitfield.type = ECU_MODULE_TYPE_WGCV;
      break;
    default:
      return E_PARAM;
  }

  RETURN_IF(instance > 31, E_PARAM);
  id->bitfield.instance = instance;
  id->bitfield.parameter = io->parameter;
  id->bitfield.read_write = io->read_write;
  return E_OK;
}

error_t calcdata_resolve(const ecu_core_ctx_t *ctx, ecu_bank_t bank,
    const ecu_core_calcdata_parameter_ref_t *ref, ecu_core_calcdata_binding_t *binding)
{
  ecu_config_parameter_id_t id = {0};
  ecu_core_runtime_value_ctx_t *value;
  error_t err;

  RETURN_IF(ctx == NULL || ref == NULL || binding == NULL, E_PARAM);
  RETURN_IF(ctx->calibration == NULL, E_NOTRDY);
  id.bitfield.entity = ECU_COMMON_ENTITY_CALCDATA;
  id.bitfield.read_write = ECU_COMMON_READ;
  switch(ref->address) {
    case CALCDATA_ADDRESS_DIRECT:
      id = ref->direct;
      id.bitfield.supported = false;
      break;
    case CALCDATA_ADDRESS_GLOBAL:
      RETURN_IF(ref->global >= ECU_CALCDATA_GLOBAL_READ_PARAM_MAX, E_PARAM);
      id.bitfield.type = ECU_CALCDATA_TYPE_GLOBAL;
      id.bitfield.parameter = ref->global;
      break;
    case CALCDATA_ADDRESS_BANK:
      RETURN_IF(ref->bank.instance_mode > CALCDATA_INSTANCE_CURRENT_BANK, E_PARAM);
      RETURN_IF(ref->bank.parameter >= ECU_CALCDATA_BANK_READ_PARAM_MAX, E_PARAM);
      if(ref->bank.instance_mode == CALCDATA_INSTANCE_FIXED) {
        bank = ref->bank.instance;
      }
      RETURN_IF(bank >= ECU_BANK_MAX, E_PARAM);
      id.bitfield.type = ECU_CALCDATA_TYPE_BANK;
      id.bitfield.instance = bank;
      id.bitfield.parameter = ref->bank.parameter;
      break;
    case CALCDATA_ADDRESS_IO:
      err = calcdata_resolve_io(ctx->calibration, bank, &ref->io, &id);
      RETURN_IF(err != E_OK, err);
      break;
    case CALCDATA_ADDRESS_CYLINDER:
      return E_NOTSUPPORT;
    default:
      return E_PARAM;
  }

  if(id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA && id.bitfield.type == ECU_CALCDATA_TYPE_CYLINDER) {
    return E_NOTSUPPORT;
  }
  if(id.bitfield.entity == ECU_COMMON_ENTITY_CALCDATA && id.bitfield.type == ECU_CALCDATA_TYPE_BANK) {
    RETURN_IF(id.bitfield.instance >= ctx->calibration->cylinders.banks_count, E_PARAM);
  }
  binding->id = id;
  err = ecu_config_common_get_parameter_ptr_by_id(id, &value);
  RETURN_IF(err != E_OK, err);
  binding->value = value;
  return E_OK;
}
