#include "pulse_contract.h"

#include <stdio.h>
#include <string.h>

static void pulse_error(pl_pulse_error_v1 *error, pl_pulse_status status,
                        uint32_t operation_index, const char *message) {
    if (error == NULL) return;
    error->status = (uint32_t)status;
    error->operation_index = operation_index;
    (void)snprintf(error->message, sizeof(error->message), "%s", message);
}

void pl_pulse_error_init(pl_pulse_error_v1 *error) {
    if (error == NULL) return;
    memset(error, 0, sizeof(*error));
    error->struct_size = (uint32_t)sizeof(*error);
    error->abi_version = PL_PULSE_ABI_VERSION;
    error->operation_index = UINT32_MAX;
}

const char *pl_pulse_status_string(pl_pulse_status status) {
    switch (status) {
        case PL_PULSE_OK: return "ok";
        case PL_PULSE_INVALID_ARGUMENT: return "invalid argument";
        case PL_PULSE_UNSUPPORTED_ABI: return "unsupported ABI";
        case PL_PULSE_LIMIT_EXCEEDED: return "limit exceeded";
        case PL_PULSE_UNKNOWN_EFFECT: return "unknown effect";
        case PL_PULSE_EFFECT_NOT_DECLARED: return "effect not declared or granted";
        case PL_PULSE_CAPABILITY_DENIED: return "capability denied";
        case PL_PULSE_INVALID_CONTEXT: return "invalid execution context";
        case PL_PULSE_INVALID_TARGET: return "invalid target";
        case PL_PULSE_RT_UNSAFE_EFFECT: return "effect is not audio real-time safe";
        case PL_PULSE_INVALID_OPERATION: return "invalid operation";
        case PL_PULSE_SCOPE_MISMATCH: return "capability scope mismatch";
        case PL_PULSE_RANGE_DENIED: return "requested range exceeds grant";
        case PL_PULSE_PHYSICAL_ACCESS_DENIED: return "physical device access is not supported";
        default: return "unknown Pulse contract status";
    }
}

static int valid_context(uint32_t context) {
    return context >= PL_PULSE_CONTEXT_CONTROL &&
           context <= PL_PULSE_CONTEXT_INSPECTION;
}

static int valid_target(uint32_t target) {
    return target >= PL_PULSE_TARGET_OFFLINE &&
           target <= PL_PULSE_TARGET_PHYSICAL;
}

static int is_read_device_operation(uint32_t kind) {
    return kind == PL_PULSE_OP_READ_IDENTITY ||
           kind == PL_PULSE_OP_READ_STATUS ||
           kind == PL_PULSE_OP_READ_TELEMETRY;
}

static int is_rt_operation(uint32_t kind) {
    return kind >= PL_PULSE_OP_RT_PROCESS_BUFFER &&
           kind <= PL_PULSE_OP_RT_PUBLISH_STATUS;
}

static uint32_t required_access(uint32_t kind) {
    if (is_read_device_operation(kind) || kind == PL_PULSE_OP_INSPECT_PACKAGE) {
        return PL_PULSE_ACCESS_READ;
    }
    if (kind == PL_PULSE_OP_WRITE_VIRTUAL_PARAMETER) {
        return PL_PULSE_ACCESS_WRITE;
    }
    return 0u;
}

static pl_pulse_status grant_match_status(
    const pl_pulse_plan_v1 *plan,
    const pl_pulse_operation_v1 *operation,
    uint32_t access) {
    uint32_t i;
    int scope_matched = 0;
    int access_matched = 0;
    int range_failed = 0;
    int call_budget_failed = 0;

    for (i = 0u; i < plan->grant_count; ++i) {
        const pl_pulse_grant_v1 *grant = &plan->grants[i];
        if (grant->operation_kind != operation->operation_kind ||
            grant->target_id != operation->target_id ||
            grant->parameter_id != operation->parameter_id) {
            continue;
        }
        scope_matched = 1;
        if ((grant->access_flags & access) != access) continue;
        access_matched = 1;

        if (operation->call_count > grant->max_calls) {
            call_budget_failed = 1;
            continue;
        }
        if (operation->min_value < grant->min_value ||
            operation->max_value > grant->max_value) {
            range_failed = 1;
            continue;
        }
        return PL_PULSE_OK;
    }

    if (call_budget_failed) return PL_PULSE_LIMIT_EXCEEDED;
    if (range_failed) return PL_PULSE_RANGE_DENIED;
    if (!scope_matched) return PL_PULSE_SCOPE_MISMATCH;
    if (!access_matched) return PL_PULSE_CAPABILITY_DENIED;
    return PL_PULSE_CAPABILITY_DENIED;
}

int32_t pl_pulse_plan_validate(const pl_pulse_plan_v1 *plan,
                               pl_pulse_error_v1 *error) {
    pl_pulse_error_v1 local_error;
    uint64_t total_calls = 0u;
    uint32_t i;

    if (error == NULL) {
        pl_pulse_error_init(&local_error);
        error = &local_error;
    } else {
        if (error->struct_size < (uint32_t)sizeof(*error) ||
            error->abi_version != PL_PULSE_ABI_VERSION) {
            return PL_PULSE_INVALID_ARGUMENT;
        }
        pl_pulse_error_init(error);
    }

    if (plan == NULL) {
        pulse_error(error, PL_PULSE_INVALID_ARGUMENT, UINT32_MAX,
                    "plan is required");
        return PL_PULSE_INVALID_ARGUMENT;
    }
    if (plan->struct_size < (uint32_t)sizeof(*plan) ||
        plan->abi_version != PL_PULSE_ABI_VERSION) {
        pulse_error(error, PL_PULSE_UNSUPPORTED_ABI, UINT32_MAX,
                    "plan ABI or structure size is unsupported");
        return PL_PULSE_UNSUPPORTED_ABI;
    }
    if (plan->reserved != 0u || plan->flags != 0u ||
        (plan->declared_effects & ~PL_PULSE_EFFECT_ALL) != 0u ||
        (plan->granted_effects & ~PL_PULSE_EFFECT_ALL) != 0u) {
        pulse_error(error, PL_PULSE_UNKNOWN_EFFECT, UINT32_MAX,
                    "unknown flags, effects or non-zero reserved fields");
        return PL_PULSE_UNKNOWN_EFFECT;
    }
    if (!valid_context(plan->context) || !valid_target(plan->target_kind)) {
        pulse_error(error, PL_PULSE_INVALID_CONTEXT, UINT32_MAX,
                    "unknown context or target kind");
        return PL_PULSE_INVALID_CONTEXT;
    }
    if (plan->operation_count == 0u ||
        plan->operation_count > PL_PULSE_MAX_OPERATIONS ||
        plan->grant_count > PL_PULSE_MAX_GRANTS ||
        plan->operations == NULL ||
        (plan->grant_count != 0u && plan->grants == NULL) ||
        plan->max_steps == 0u || plan->max_steps > PL_PULSE_MAX_STEPS ||
        plan->max_memory_bytes > PL_PULSE_MAX_MEMORY_BYTES ||
        plan->max_queue_items > PL_PULSE_MAX_QUEUE_ITEMS) {
        pulse_error(error, PL_PULSE_LIMIT_EXCEEDED, UINT32_MAX,
                    "operation, grant or resource budget is outside limits");
        return PL_PULSE_LIMIT_EXCEEDED;
    }
    if ((plan->declared_effects & ~plan->granted_effects) != 0u) {
        pulse_error(error, PL_PULSE_EFFECT_NOT_DECLARED, UINT32_MAX,
                    "declared effects exceed the granted effect set");
        return PL_PULSE_EFFECT_NOT_DECLARED;
    }

    if (plan->target_kind == PL_PULSE_TARGET_PHYSICAL &&
        (plan->declared_effects &
         (PL_PULSE_EFFECT_DEVICE_READ | PL_PULSE_EFFECT_DEVICE_WRITE)) != 0u) {
        pulse_error(error, PL_PULSE_PHYSICAL_ACCESS_DENIED, UINT32_MAX,
                    "this validator does not admit physical device access");
        return PL_PULSE_PHYSICAL_ACCESS_DENIED;
    }

    if (plan->context == PL_PULSE_CONTEXT_AUDIO_RT) {
        if (plan->target_kind != PL_PULSE_TARGET_OFFLINE ||
            plan->max_memory_bytes != 0u ||
            plan->max_queue_items == 0u ||
            (plan->declared_effects & ~PL_PULSE_EFFECT_AUDIO_RT_SAFE) != 0u) {
            pulse_error(error, PL_PULSE_RT_UNSAFE_EFFECT, UINT32_MAX,
                        "audio RT requires offline target, zero allocation budget and RT-safe effects");
            return PL_PULSE_RT_UNSAFE_EFFECT;
        }
    } else if (plan->max_queue_items > 0u &&
               plan->context != PL_PULSE_CONTEXT_CONTROL &&
               plan->context != PL_PULSE_CONTEXT_WORKER) {
        pulse_error(error, PL_PULSE_INVALID_CONTEXT, UINT32_MAX,
                    "queue budgets are only valid for control or worker contexts outside audio RT");
        return PL_PULSE_INVALID_CONTEXT;
    }

    for (i = 0u; i < plan->grant_count; ++i) {
        const pl_pulse_grant_v1 *grant = &plan->grants[i];
        if (grant->struct_size < (uint32_t)sizeof(*grant) ||
            grant->abi_version != PL_PULSE_ABI_VERSION) {
            pulse_error(error, PL_PULSE_UNSUPPORTED_ABI, i,
                        "grant ABI or structure size is unsupported");
            return PL_PULSE_UNSUPPORTED_ABI;
        }
        if (grant->reserved != 0u || grant->max_calls == 0u ||
            (grant->access_flags & ~(PL_PULSE_ACCESS_READ | PL_PULSE_ACCESS_WRITE)) != 0u ||
            grant->access_flags == 0u || grant->min_value > grant->max_value) {
            pulse_error(error, PL_PULSE_INVALID_ARGUMENT, i,
                        "grant contains invalid access flags, range or reserved data");
            return PL_PULSE_INVALID_ARGUMENT;
        }
    }

    for (i = 0u; i < plan->operation_count; ++i) {
        const pl_pulse_operation_v1 *operation = &plan->operations[i];
        uint32_t access = required_access(operation->operation_kind);

        if (operation->struct_size < (uint32_t)sizeof(*operation) ||
            operation->abi_version != PL_PULSE_ABI_VERSION) {
            pulse_error(error, PL_PULSE_UNSUPPORTED_ABI, i,
                        "operation ABI or structure size is unsupported");
            return PL_PULSE_UNSUPPORTED_ABI;
        }
        if (operation->reserved != 0u || operation->operation_id != i ||
            operation->call_count == 0u ||
            operation->min_value > operation->max_value) {
            pulse_error(error, PL_PULSE_INVALID_ARGUMENT, i,
                        "operation identifier, range or reserved data is invalid");
            return PL_PULSE_INVALID_ARGUMENT;
        }
        if ((operation->required_effects & ~PL_PULSE_EFFECT_ALL) != 0u) {
            pulse_error(error, PL_PULSE_UNKNOWN_EFFECT, i,
                        "operation declares an unknown effect");
            return PL_PULSE_UNKNOWN_EFFECT;
        }
        if ((operation->required_effects & ~plan->declared_effects) != 0u) {
            pulse_error(error, PL_PULSE_EFFECT_NOT_DECLARED, i,
                        "operation requires an undeclared effect");
            return PL_PULSE_EFFECT_NOT_DECLARED;
        }
        if (UINT64_MAX - total_calls < operation->call_count) {
            pulse_error(error, PL_PULSE_LIMIT_EXCEEDED, i,
                        "operation call budget overflows");
            return PL_PULSE_LIMIT_EXCEEDED;
        }
        total_calls += operation->call_count;

        if (is_rt_operation(operation->operation_kind)) {
            if (plan->context != PL_PULSE_CONTEXT_AUDIO_RT ||
                plan->target_kind != PL_PULSE_TARGET_OFFLINE ||
                (operation->required_effects & ~PL_PULSE_EFFECT_AUDIO_RT_SAFE) != 0u) {
                pulse_error(error, PL_PULSE_RT_UNSAFE_EFFECT, i,
                            "RT operation requires the audio_rt context and RT-safe effects");
                return PL_PULSE_RT_UNSAFE_EFFECT;
            }
            continue;
        }
        if (plan->context == PL_PULSE_CONTEXT_AUDIO_RT) {
            pulse_error(error, PL_PULSE_INVALID_OPERATION, i,
                        "driver and host operations are forbidden in audio_rt");
            return PL_PULSE_INVALID_OPERATION;
        }
        if (operation->operation_kind == PL_PULSE_OP_INSPECT_PACKAGE) {
            if (plan->context != PL_PULSE_CONTEXT_INSPECTION ||
                plan->target_kind != PL_PULSE_TARGET_INSPECTION_ONLY ||
                operation->required_effects != PL_PULSE_EFFECT_FILE_READ) {
                pulse_error(error, PL_PULSE_INVALID_CONTEXT, i,
                            "package inspection is limited to read-only inspection context");
                return PL_PULSE_INVALID_CONTEXT;
            }
        } else if (is_read_device_operation(operation->operation_kind)) {
            if ((plan->context != PL_PULSE_CONTEXT_CONTROL &&
                 plan->context != PL_PULSE_CONTEXT_DRIVER &&
                 plan->context != PL_PULSE_CONTEXT_INSPECTION) ||
                (plan->target_kind != PL_PULSE_TARGET_INSPECTION_ONLY &&
                 plan->target_kind != PL_PULSE_TARGET_VIRTUAL) ||
                operation->required_effects != PL_PULSE_EFFECT_DEVICE_READ) {
                pulse_error(error, PL_PULSE_INVALID_CONTEXT, i,
                            "device reads require an inspection or virtual target in a non-RT context");
                return PL_PULSE_INVALID_CONTEXT;
            }
        } else if (operation->operation_kind == PL_PULSE_OP_WRITE_VIRTUAL_PARAMETER) {
            if ((plan->context != PL_PULSE_CONTEXT_CONTROL &&
                 plan->context != PL_PULSE_CONTEXT_DRIVER) ||
                plan->target_kind != PL_PULSE_TARGET_VIRTUAL ||
                operation->required_effects != PL_PULSE_EFFECT_DEVICE_WRITE) {
                pulse_error(error, PL_PULSE_PHYSICAL_ACCESS_DENIED, i,
                            "writes are admitted only for explicit virtual targets");
                return PL_PULSE_PHYSICAL_ACCESS_DENIED;
            }
        } else {
            pulse_error(error, PL_PULSE_INVALID_OPERATION, i,
                        "operation kind is not part of Pulse contract v1");
            return PL_PULSE_INVALID_OPERATION;
        }

        if (access == 0u) {
            pulse_error(error, PL_PULSE_INVALID_OPERATION, i,
                        "operation has no capability mapping");
            return PL_PULSE_INVALID_OPERATION;
        }
        {
            const pl_pulse_status grant_status =
                grant_match_status(plan, operation, access);
            if (grant_status != PL_PULSE_OK) {
                pulse_error(error, grant_status, i,
                            pl_pulse_status_string(grant_status));
                return grant_status;
            }
        }
    }

    if (total_calls > plan->max_steps) {
        pulse_error(error, PL_PULSE_LIMIT_EXCEEDED, UINT32_MAX,
                    "operation call count exceeds max_steps");
        return PL_PULSE_LIMIT_EXCEEDED;
    }

    if (error != NULL) {
        error->status = PL_PULSE_OK;
        error->operation_index = UINT32_MAX;
        error->message[0] = '\0';
    }
    return PL_PULSE_OK;
}
