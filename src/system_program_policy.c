#include "dak/system/program_policy.h"

#define DAK_SYSTEM_PROGRAM_KNOWN_FLAGS \
    (DAK_SYSTEM_PROGRAM_FLAG_DRY_RUN | DAK_SYSTEM_PROGRAM_FLAG_OPERATOR_CONSENT | \
     DAK_SYSTEM_PROGRAM_FLAG_ELEVATED_CONSENT)

static bool effect_valid(uint32_t effect_class)
{
    return effect_class >= DAK_SYSTEM_PROGRAM_EFFECT_READ_ONLY &&
           effect_class <= DAK_SYSTEM_PROGRAM_EFFECT_POWER;
}

static bool action_valid(uint32_t action)
{
    return action >= DAK_SYSTEM_PROGRAM_INSPECT &&
           action <= DAK_SYSTEM_PROGRAM_APPLY;
}

static bool effect_requires_elevation(uint32_t effect_class)
{
    return effect_class == DAK_SYSTEM_PROGRAM_EFFECT_PRIVILEGED ||
           effect_class == DAK_SYSTEM_PROGRAM_EFFECT_DEVICE ||
           effect_class == DAK_SYSTEM_PROGRAM_EFFECT_POWER;
}

dak_system_program_decision_v1 dak_system_program_decide_v1(
    const dak_system_program_descriptor_v1 *descriptor,
    const dak_system_program_request_v1 *request,
    uint64_t granted_capability_mask,
    uint64_t previous_sequence,
    bool native_provider_registered)
{
    uint64_t required_capabilities;

    if (descriptor == NULL || request == NULL) {
        return DAK_SYSTEM_PROGRAM_DENY_INVALID;
    }
    if (descriptor->abi_version != DAK_SYSTEM_PROGRAM_ABI_V1 ||
        request->abi_version != DAK_SYSTEM_PROGRAM_ABI_V1) {
        return DAK_SYSTEM_PROGRAM_DENY_ABI;
    }
    if (descriptor->program_id == 0u ||
        descriptor->program_id > DAK_SYSTEM_PROGRAM_COUNT ||
        request->program_id != descriptor->program_id) {
        return DAK_SYSTEM_PROGRAM_DENY_ID;
    }
    if (request->principal_id == 0u || request->principal_generation == 0u) {
        return DAK_SYSTEM_PROGRAM_DENY_PRINCIPAL;
    }
    if (previous_sequence == UINT64_MAX ||
        request->sequence != previous_sequence + UINT64_C(1)) {
        return DAK_SYSTEM_PROGRAM_DENY_SEQUENCE;
    }
    if (descriptor->maximum_payload_bytes == 0u ||
        descriptor->maximum_payload_bytes > DAK_SYSTEM_PROGRAM_MAX_PAYLOAD_BYTES ||
        request->payload_bytes > descriptor->maximum_payload_bytes) {
        return DAK_SYSTEM_PROGRAM_DENY_PAYLOAD;
    }
    if (request->reserved != 0u) {
        return DAK_SYSTEM_PROGRAM_DENY_INVALID;
    }
    if (!action_valid(request->action)) {
        return DAK_SYSTEM_PROGRAM_DENY_ACTION;
    }
    if ((request->flags & ~((uint32_t)DAK_SYSTEM_PROGRAM_KNOWN_FLAGS)) != 0u) {
        return DAK_SYSTEM_PROGRAM_DENY_FLAGS;
    }
    if (!effect_valid(descriptor->effect_class) ||
        descriptor->read_capability_mask == 0u ||
        descriptor->manage_capability_mask == 0u) {
        return DAK_SYSTEM_PROGRAM_DENY_INVALID;
    }

    if (request->action == DAK_SYSTEM_PROGRAM_INSPECT ||
        request->action == DAK_SYSTEM_PROGRAM_VALIDATE) {
        required_capabilities = descriptor->read_capability_mask;
    } else {
        required_capabilities = descriptor->manage_capability_mask;
    }
    if ((granted_capability_mask & required_capabilities) != required_capabilities) {
        return DAK_SYSTEM_PROGRAM_DENY_CAPABILITY;
    }

    if (request->action == DAK_SYSTEM_PROGRAM_INSPECT ||
        request->action == DAK_SYSTEM_PROGRAM_VALIDATE) {
        return DAK_SYSTEM_PROGRAM_POLICY_ALLOWED;
    }
    if (request->action == DAK_SYSTEM_PROGRAM_PREPARE) {
        if ((request->flags & DAK_SYSTEM_PROGRAM_FLAG_DRY_RUN) == 0u) {
            return DAK_SYSTEM_PROGRAM_DENY_FLAGS;
        }
        return DAK_SYSTEM_PROGRAM_PLAN_READY;
    }

    if (descriptor->effect_class == DAK_SYSTEM_PROGRAM_EFFECT_READ_ONLY) {
        return DAK_SYSTEM_PROGRAM_DENY_READ_ONLY_EFFECT;
    }
    if ((request->flags & DAK_SYSTEM_PROGRAM_FLAG_DRY_RUN) != 0u) {
        return DAK_SYSTEM_PROGRAM_DENY_FLAGS;
    }
    if ((request->flags & DAK_SYSTEM_PROGRAM_FLAG_OPERATOR_CONSENT) == 0u) {
        return DAK_SYSTEM_PROGRAM_NEEDS_OPERATOR_CONSENT;
    }
    if (effect_requires_elevation(descriptor->effect_class) &&
        (request->flags & DAK_SYSTEM_PROGRAM_FLAG_ELEVATED_CONSENT) == 0u) {
        return DAK_SYSTEM_PROGRAM_NEEDS_ELEVATED_CONSENT;
    }

    /*
     * Registration is only an admission signal for the caller. The caller
     * still owns provider dispatch, audit recording and resource reservation.
     */
    return native_provider_registered
        ? DAK_SYSTEM_PROGRAM_PROVIDER_DISPATCH_READY
        : DAK_SYSTEM_PROGRAM_NATIVE_PROVIDER_REQUIRED;
}
