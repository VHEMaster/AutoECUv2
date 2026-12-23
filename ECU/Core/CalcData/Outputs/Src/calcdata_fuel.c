/*
 * calcdata_fuel.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_STEP_COUNTER,
  CALCDATA_INJECTION_STEP_STARTUP,
  CALCDATA_INJECTION_STEP_BASE,
  CALCDATA_INJECTION_STEP_AFTERSTART,
  CALCDATA_INJECTION_STEP_WARMUP,
  CALCDATA_INJECTION_STEP_MASS,
  CALCDATA_INJECTION_STEP_PHASE,
  CALCDATA_INJECTION_STEP_ALLOWED,
  CALCDATA_INJECTION_STEP_WRITE,
}ecu_core_calcdata_injection_step_t;

static void fuel_counter(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_startup(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_base(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_afterstart(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_warmup(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_mass(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_phase(ecu_core_ctx_t *ctx, const void *userdata);
static void fuel_allowed(ecu_core_ctx_t *ctx, const void *userdata);
static error_t injection_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void injection_write(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t injection_counter_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_DIRECT,
            .direct.bitfield = {
                .entity = ECU_COMMON_ENTITY_TIMING,
                .type = ECU_TIMING_TYPE_BASE,
                .instance = ECU_TIMING_BASE_1,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_TIMING_BASE_READ_PARAM_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_DIRECT,
            .direct.bitfield = {
                .entity = ECU_COMMON_ENTITY_TIMING,
                .type = ECU_TIMING_TYPE_BASE,
                .instance = ECU_TIMING_BASE_1,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_TIMING_BASE_READ_PARAM_REVS_COUNT
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_counter_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_STARTUP_REVS
    },
};

static const ecu_core_calcdata_dependency_t injection_startup_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_STARTUP_REVS
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_LARGE_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_POS_INJ_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_startup_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_STARTUP_MASS
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_base_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_TO_FUEL_RATIO
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_base_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_BASE_MASS
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_afterstart_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_TIME
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_CORR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_afterstart_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_AFTERSTART
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_warmup_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_WARMUP_IDLE_INJ_CORR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_warmup_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_WARMUP
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_mass_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_STARTUP_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_BASE_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_AFTERSTART
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_WARMUP
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_INJ_DURATION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_mass_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_RUNUP_FACTOR
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_phase_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_RUNUP_FACTOR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_INJECTION_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_phase_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_FINAL_PHASE
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_allowed_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_FINAL_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t injection_allowed_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_ALLOWED
        }
    },
};

static const ecu_core_calcdata_dependency_t injection_write_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_ALLOWED
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_FINAL_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_FPS_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_THROTTLE_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_FTS_TEMPERATURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_step_t injection_steps[] = {
    {
        .id = CALCDATA_INJECTION_STEP_COUNTER,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = fuel_counter,
        .dependencies = injection_counter_dependencies,
        .dependencies_count = ITEMSOF(injection_counter_dependencies),
        .outputs = injection_counter_outputs,
        .outputs_count = ITEMSOF(injection_counter_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_STARTUP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_startup,
        .dependencies = injection_startup_dependencies,
        .dependencies_count = ITEMSOF(injection_startup_dependencies),
        .outputs = injection_startup_outputs,
        .outputs_count = ITEMSOF(injection_startup_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_BASE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_base,
        .dependencies = injection_base_dependencies,
        .dependencies_count = ITEMSOF(injection_base_dependencies),
        .outputs = injection_base_outputs,
        .outputs_count = ITEMSOF(injection_base_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_AFTERSTART,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_afterstart,
        .dependencies = injection_afterstart_dependencies,
        .dependencies_count = ITEMSOF(injection_afterstart_dependencies),
        .outputs = injection_afterstart_outputs,
        .outputs_count = ITEMSOF(injection_afterstart_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_WARMUP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_warmup,
        .dependencies = injection_warmup_dependencies,
        .dependencies_count = ITEMSOF(injection_warmup_dependencies),
        .outputs = injection_warmup_outputs,
        .outputs_count = ITEMSOF(injection_warmup_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_MASS,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_mass,
        .dependencies = injection_mass_dependencies,
        .dependencies_count = ITEMSOF(injection_mass_dependencies),
        .outputs = injection_mass_outputs,
        .outputs_count = ITEMSOF(injection_mass_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_PHASE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_phase,
        .dependencies = injection_phase_dependencies,
        .dependencies_count = ITEMSOF(injection_phase_dependencies),
        .outputs = injection_phase_outputs,
        .outputs_count = ITEMSOF(injection_phase_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_ALLOWED,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_allowed,
        .dependencies = injection_allowed_dependencies,
        .dependencies_count = ITEMSOF(injection_allowed_dependencies),
        .outputs = injection_allowed_outputs,
        .outputs_count = ITEMSOF(injection_allowed_outputs),
    },
    {
        .id = CALCDATA_INJECTION_STEP_WRITE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = injection_write,
        .configure = injection_write_configure,
        .dependencies = injection_write_dependencies,
        .dependencies_count = ITEMSOF(injection_write_dependencies),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_injection = {
    .id = CALCDATA_NODE_INJECTION,
    .steps = injection_steps,
    .steps_count = ITEMSOF(injection_steps),
};

static void fuel_counter(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *speed = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *revs = step->inputs[2].value;
  const ecu_config_calcdata_setup_t *setup = &ctx->calibration->calcdata.setup;
  uint32_t count = ctx->runtime.global.misc.injection_startup_revs_counter;
  uint32_t current = revs->valid && revs->value >= 0 && revs->value < 4294967296.0f ? (uint32_t)revs->value : 0;

  if(!speed->valid || !revs->valid || ecu_get_value_safe(runup, 0)) {
    count = 0;
  } else {
    count += current - ctx->runtime.global.misc.injection_revs_counter;
    if(count >= setup->startup_transition_reset && count >= setup->startup_large_revs) {
      count = 0;
    }
  }
  ctx->runtime.global.misc.injection_revs_counter = current;
  ctx->runtime.global.misc.injection_startup_revs_counter = count;
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = count, .valid = true });
}

static void fuel_startup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *count = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *large = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *small = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[3].value;
  const ecu_config_calcdata_setup_t *setup = &ctx->calibration->calcdata.setup;
  float delta = count->value - setup->startup_large_revs;
  float mass = large->value;

  if(delta >= setup->startup_large_to_small_trans_revs) {
    mass = small->value;
  } else if(delta >= 0.0f) {
    mass = BLEND(large->value, small->value, delta / setup->startup_large_to_small_trans_revs);
  }
  if(position->valid) {
    mass *= position->value;
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = mass, .valid = true });
}

static void fuel_base(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *afr = step->inputs[1].value;
  float mass = 0.0f;

  if(charge->valid && afr->valid && afr->value > 0.0f) {
    mass = charge->value / afr->value;
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = mass, .valid = true });
}

static void fuel_afterstart(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *total = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[2].value;
  float factor = 1.0f;

  if(duration->value > 0.0f && total->value < duration->value) {
    factor += correction->value * (1.0f - total->value / duration->value);
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = factor, .valid = true });
}

static void fuel_warmup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[1].value;
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = ecu_get_value_safe(idle, 0) ? 1.0f + correction->value : 1.0f, .valid = true });
}

static void fuel_mass(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *cold = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *warm = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *small = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[6].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[7].value;
  float mass = startup->value;
  float factor = 0.0f;

  if(ecu_get_value_safe(runup, 0)) {
    mass = base->value * cold->value * warm->value;
    factor = 1.0f;
    if(mass < small->value && duration->value > 0.0f && elapsed->value < duration->value) {
      factor = elapsed->value / duration->value;
      mass = BLEND(small->value, mass, factor);
    }
  }
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = mass, .valid = true });
  calcdata_step_publish(ctx, step, 1, (ecu_core_runtime_value_ctx_t){ .value = factor, .valid = true });
}

static void fuel_phase(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *factor = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[2].value;
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = BLEND(startup->value, running->value, factor->value), .valid = true });
}

static void fuel_allowed(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *mass = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *phase = step->inputs[1].value;
  calcdata_step_publish(ctx, step, 0, (ecu_core_runtime_value_ctx_t){ .value = mass->valid && phase->valid, .valid = true });
}

static error_t injection_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_INJECTION,
          .instance = ECU_TIMING_INJECTION_1,
          .read_write = ECU_COMMON_WRITE
      }
  };
  uint32_t count = ECU_TIMING_INJECTION_WRITE_PARAM_B1_END - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + 1;
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < count; i++) {
      output.direct.bitfield.parameter = ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + builder->instance->location.bank * count + i;
      err = calcdata_builder_output(builder, &output);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void injection_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *allowed = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *mass = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *phase = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *pressure = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *bps = step->inputs[4].value;
  const ecu_core_runtime_value_ctx_t *throttle = step->inputs[5].value;
  const ecu_core_runtime_value_ctx_t *map = step->inputs[6].value;
  const ecu_core_runtime_value_ctx_t *temperature = step->inputs[7].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_INJECTION][ECU_TIMING_INJECTION_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_ALLOWED] = *allowed;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_MASS] = *mass;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_PHASE] = *phase;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_PRESSURE] = *pressure;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_BAROMETRIC_PRESSURE] = *bps;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_THROTTLE_PRESSURE] = *throttle;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_MANIFOLD_PRESSURE] = *map;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_TEMPERATURE] = *temperature;
}

error_t calcdata_injection_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_injection;
  } while(0);

  return err;
}
