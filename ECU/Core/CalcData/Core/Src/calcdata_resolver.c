/*
 * calcdata_resolver.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_resolver.h"
#include "config_global.h"
#include "config_common.h"

static error_t calcdata_resolve_io(const ecu_config_engine_calibration_t *cal, ecu_bank_t bank,
    const ecu_core_calcdata_io_ref_t *io, ecu_config_parameter_id_t *id)
{
  const ecu_config_common_io_role_t *binding;
  ecu_config_common_io_scope_t scope = ECU_COMMON_IO_SHARED;

  RETURN_IF(io->instance_mode > CALCDATA_INSTANCE_CURRENT_BANK || io->role >= CALCDATA_IO_ROLE_MAX, E_PARAM);
  binding = ecu_config_common_get_io_role(io->role);
  RETURN_IF(binding == NULL, E_NOTRDY);
  if(binding->scopes > 1u) {
    if(io->instance_mode == CALCDATA_INSTANCE_FIXED) {
      bank = io->instance;
    }
    RETURN_IF(bank >= cal->cylinders.banks_count || bank >= ECU_BANK_MAX, E_PARAM);
    scope = ECU_COMMON_IO_BANK_1 + bank;
  }

  return ecu_config_common_resolve_io(io->role, scope, io->slot, io->read_write, io->parameter, id);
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
