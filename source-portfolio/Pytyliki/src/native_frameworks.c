#include "native_frameworks.h"

#include <limits.h>
#include <string.h>

#define PL_NF_KNOWN_TRAP_FLAGS (PL_NF_TRAP_BOUNDED | PL_NF_TRAP_NO_BLOCK | \
                                PL_NF_TRAP_NO_ALLOC)
#define PL_NF_KNOWN_REGISTER_FLAGS (PL_NF_REGISTER_READ | PL_NF_REGISTER_WRITE | \
                                    PL_NF_REGISTER_READ_SIDE_EFFECT | \
                                    PL_NF_REGISTER_WRITE_SIDE_EFFECT)
#define PL_NF_KNOWN_FREESTANDING_FLAGS (PL_NF_FREESTANDING_USES_LIBC | \
                                        PL_NF_FREESTANDING_USES_GC | \
                                        PL_NF_FREESTANDING_USES_EXCEPTIONS | \
                                        PL_NF_FREESTANDING_THREAD_RUNTIME | \
                                        PL_NF_FREESTANDING_HIDDEN_ALLOCATION | \
                                        PL_NF_FREESTANDING_DYNAMIC_STACK | \
                                        PL_NF_FREESTANDING_TLS)

static const pl_nf_framework_info framework_catalog[] = {
    {PL_NF_FRAMEWORK_BIG_NATIVE_ONE, "BIG NATIVE One", "target",
     "Native target identity, machine envelope and versioned platform profile.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_GROW_HYPER_SINGLE, "GROW HYPER Single", "topology",
     "Logical CPU, package, core, thread and APIC topology with fixed capacity.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_KLOP_SU_UNIQUE, "KLOP SU Unique", "address-space",
     "Distinct physical, virtual, MMIO and port-I/O address identities.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_KLO_SOP_ANY, "KLO SOP Any", "memory-layout",
     "Explicit aggregate layout, field extent, size, alignment and packed rules.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_F_SUPREME_SOME, "F SUPREME Some", "dma",
     "DMA buffer extent, direction, alignment, boundary and mapped-region checks.",
     PL_NF_MATURITY_TARGET_BACKEND_REQUIRED},
    {PL_NF_FRAMEWORK_RETRY_SUPRA_ANOTHER, "RETRY SUPRA Another", "retry",
     "Bounded deterministic retry budgets and saturating delay schedules.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_RETURN_GOD_CERTAIN, "RETURN GOD Certain", "result",
     "Versioned operation results with explicit completion and partial-result rules.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_OBSESSION_BOG_SPECIFIC, "OBSESSION BOG Specific", "cpu-registers",
     "Capability-gated CPU register reads and writes through a target backend.",
     PL_NF_MATURITY_TARGET_BACKEND_REQUIRED},
    {PL_NF_FRAMEWORK_PLAGUE_LEVEL_INDIVIDUAL, "PLAGUE LEVEL Individual", "mmio",
     "Typed device-register descriptors, access masks and explicit side-effect gates.",
     PL_NF_MATURITY_TARGET_BACKEND_REQUIRED},
    {PL_NF_FRAMEWORK_VER_JUDO_PARTICULAR, "VER JUDO Particular", "interrupts",
     "Fixed-capacity IRQ and exception dispatch contracts for bounded handlers.",
     PL_NF_MATURITY_TARGET_BACKEND_REQUIRED},
    {PL_NF_FRAMEWORK_DER_JUSTICE_SOLE, "DER JUSTICE Sole", "ownership",
     "Generation-checked single-owner leases with explicit claim, transfer and release.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_DIR_SERUM_INDIVIDUALIZED, "DIR SERUM Individualized", "atomics",
     "C11 atomic load, store, add and compare-exchange with validated memory order.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_TYP_SR_SINGULAR, "TYP SR Singular", "abi",
     "Explicit pointer representation, endian, calling convention and stack alignment.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_TU_CONN_ATYPICAL, "TU CONN Atypical", "instructions",
     "Target-supplied intrinsic and instruction gateway with privileged-operation gates.",
     PL_NF_MATURITY_TARGET_BACKEND_REQUIRED},
    {PL_NF_FRAMEWORK_VA_CONNECTIVE_DISTINCT, "VA CONNECTIVE Distinct", "device-identity",
     "Typed PCI, USB, ACPI and platform identities without implicit enumeration.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_VQ_ASSAULT_STANDALONE, "VQ ASSAULT Standalone", "freestanding",
     "No-hidden-runtime profile for entrypoint, stack and freestanding constraints.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_BOMOND_BIG_EXCLUSIVE, "BOMOND BIG Exclusive", "capabilities",
     "Explicit allow/deny capability sets with deny precedence and generations.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_BAMOND_TROUBLE_INDEPENDENT, "BAMOND TROUBLE Independent", "per-cpu",
     "Caller-indexed, fixed-capacity CPU-local counters without hidden allocation.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_FEL_FIRE_UNSPECIFIED, "FEL FIRE Unspecified", "evidence",
     "Tri-state hardware-feature observations where unknown is not treated as false.",
     PL_NF_MATURITY_REFERENCE_MODEL},
    {PL_NF_FRAMEWORK_SYSTEM_MAKER_ONE_OF_A_KIND, "SYSTEM MAKER One-of-a-kind", "system-profile",
     "Read-only composition and validation of target, memory, topology, ABI and evidence.",
     PL_NF_MATURITY_REFERENCE_MODEL}
};

static int is_power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int range_end_u64(uint64_t base, uint64_t size, uint64_t *out_end) {
    if (out_end == NULL || size == 0u || size > UINT64_MAX - base) return 0;
    *out_end = base + size;
    return 1;
}

static int fixed_string_valid(const char *value, size_t capacity,
                              int require_nonempty) {
    const char *terminator;
    if (value == NULL || capacity == 0u) return 0;
    terminator = (const char *)memchr(value, '\0', capacity);
    if (terminator == NULL) return 0;
    return !require_nonempty || terminator != value;
}

static pl_nf_status map_low_level_status(pl_ll_status status) {
    switch (status) {
        case PL_LL_OK: return PL_NF_OK;
        case PL_LL_INVALID_ARGUMENT: return PL_NF_INVALID_ARGUMENT;
        case PL_LL_OUT_OF_RANGE: return PL_NF_OUT_OF_RANGE;
        case PL_LL_OVERLAP: return PL_NF_OVERLAP;
        case PL_LL_PERMISSION_DENIED: return PL_NF_PERMISSION_DENIED;
        case PL_LL_CAPABILITY_DENIED: return PL_NF_CAPABILITY_DENIED;
        case PL_LL_UNSUPPORTED: return PL_NF_UNSUPPORTED;
        case PL_LL_BACKEND_ERROR: return PL_NF_BACKEND_ERROR;
        case PL_LL_CAPACITY_EXCEEDED: return PL_NF_CAPACITY_EXCEEDED;
        case PL_LL_NOT_FOUND: return PL_NF_NOT_FOUND;
        case PL_LL_INVALID_STATE: return PL_NF_INVALID_STATE;
        default: return PL_NF_BACKEND_ERROR;
    }
}

static pl_nf_status memory_map_validate(const pl_ll_memory_map *memory_map) {
    pl_ll_memory_map checked;
    size_t index;
    pl_ll_status status;
    if (memory_map == NULL || memory_map->address_bits == 0u ||
        memory_map->address_bits > 64u ||
        memory_map->count > PL_LL_MAX_REGIONS) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_ll_memory_map_init(&checked, memory_map->address_bits);
    if (status != PL_LL_OK) return map_low_level_status(status);
    for (index = 0u; index < memory_map->count; ++index) {
        status = pl_ll_memory_map_add(&checked, &memory_map->regions[index]);
        if (status != PL_LL_OK) return map_low_level_status(status);
    }
    return PL_NF_OK;
}

static uint64_t width_mask(uint8_t width_bytes) {
    if (width_bytes == 8u) return UINT64_MAX;
    if (width_bytes == 0u || width_bytes > 8u) return 0u;
    return (UINT64_C(1) << (width_bytes * 8u)) - 1u;
}

size_t pl_nf_framework_count(void) {
    return sizeof(framework_catalog) / sizeof(framework_catalog[0]);
}

const pl_nf_framework_info *pl_nf_framework_at(size_t index) {
    if (index >= pl_nf_framework_count()) return NULL;
    return &framework_catalog[index];
}

const pl_nf_framework_info *pl_nf_framework_find(pl_nf_framework_id id) {
    size_t index;
    for (index = 0u; index < pl_nf_framework_count(); ++index) {
        if (framework_catalog[index].id == id) return &framework_catalog[index];
    }
    return NULL;
}

const char *pl_nf_status_string(pl_nf_status status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "out-of-range", "overlap",
        "permission-denied", "capability-denied", "unsupported",
        "backend-error", "capacity-exceeded", "not-found",
        "invalid-state", "stale-generation"
    };
    return (unsigned)status < (sizeof(names) / sizeof(names[0]))
        ? names[(unsigned)status] : "unknown";
}

/* BOMOND BIG Exclusive */

pl_nf_status pl_nf_capability_validate(const pl_nf_capability_set *capabilities) {
    if (capabilities == NULL ||
        ((capabilities->granted | capabilities->denied) & ~PL_NF_CAP_KNOWN) != 0u ||
        (capabilities->granted & capabilities->denied) != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    return PL_NF_OK;
}

pl_nf_status pl_nf_capability_check(const pl_nf_capability_set *capabilities,
                                    uint64_t required) {
    pl_nf_status status = pl_nf_capability_validate(capabilities);
    if (status != PL_NF_OK) return status;
    if (required == 0u || (required & ~PL_NF_CAP_KNOWN) != 0u)
        return PL_NF_INVALID_ARGUMENT;
    if ((capabilities->denied & required) != 0u ||
        (capabilities->granted & required) != required)
        return PL_NF_CAPABILITY_DENIED;
    return PL_NF_OK;
}

/* GROW HYPER Single */

void pl_nf_topology_init(pl_nf_topology *topology) {
    if (topology == NULL) return;
    memset(topology, 0, sizeof(*topology));
    topology->version = PL_NF_ABI_VERSION;
}

pl_nf_status pl_nf_topology_add(pl_nf_topology *topology,
                                const pl_nf_cpu *cpu) {
    size_t index;
    if (topology == NULL || cpu == NULL ||
        topology->version != PL_NF_ABI_VERSION ||
        topology->count > PL_NF_MAX_CPUS ||
        cpu->state < PL_NF_CPU_ONLINE || cpu->state > PL_NF_CPU_DISABLED) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < topology->count; ++index) {
        const pl_nf_cpu *existing = &topology->cpus[index];
        if (existing->logical_id == cpu->logical_id ||
            existing->apic_id == cpu->apic_id ||
            (existing->package_id == cpu->package_id &&
             existing->core_id == cpu->core_id &&
             existing->thread_id == cpu->thread_id)) {
            return PL_NF_OVERLAP;
        }
    }
    if (topology->count >= PL_NF_MAX_CPUS) return PL_NF_CAPACITY_EXCEEDED;
    topology->cpus[topology->count++] = *cpu;
    return PL_NF_OK;
}

pl_nf_status pl_nf_topology_validate(const pl_nf_topology *topology,
                                     uint32_t expected_logical_cpus) {
    size_t index;
    uint32_t online = 0u;
    if (topology == NULL || topology->version != PL_NF_ABI_VERSION ||
        topology->count == 0u || topology->count > PL_NF_MAX_CPUS ||
        expected_logical_cpus == 0u || expected_logical_cpus > PL_NF_MAX_CPUS ||
        topology->count != (size_t)expected_logical_cpus) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < topology->count; ++index) {
        const pl_nf_cpu *cpu = &topology->cpus[index];
        size_t other;
        if (cpu->logical_id >= expected_logical_cpus ||
            cpu->state < PL_NF_CPU_ONLINE || cpu->state > PL_NF_CPU_DISABLED)
            return PL_NF_INVALID_ARGUMENT;
        if (cpu->state == PL_NF_CPU_ONLINE) ++online;
        for (other = index + 1u; other < topology->count; ++other) {
            const pl_nf_cpu *candidate = &topology->cpus[other];
            if (cpu->logical_id == candidate->logical_id ||
                cpu->apic_id == candidate->apic_id ||
                (cpu->package_id == candidate->package_id &&
                 cpu->core_id == candidate->core_id &&
                 cpu->thread_id == candidate->thread_id)) {
                return PL_NF_OVERLAP;
            }
        }
    }
    return online == 0u ? PL_NF_INVALID_STATE : PL_NF_OK;
}

/* KLOP SU Unique */

pl_nf_status pl_nf_address_validate(const pl_nf_address *address) {
    uint64_t end;
    if (address == NULL || address->address_bits == 0u ||
        address->address_bits > 64u || address->length == 0u ||
        address->space < PL_NF_ADDRESS_PHYSICAL ||
        address->space > PL_NF_ADDRESS_PORT_IO ||
        !range_end_u64(address->value, address->length, &end)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (address->address_bits < 64u &&
        end > (UINT64_C(1) << address->address_bits)) {
        return PL_NF_OUT_OF_RANGE;
    }
    if (address->space == PL_NF_ADDRESS_PORT_IO &&
        end > UINT64_C(0x10000)) {
        return PL_NF_OUT_OF_RANGE;
    }
    return PL_NF_OK;
}

pl_nf_status pl_nf_address_offset(const pl_nf_address *base,
                                  uint64_t offset, uint64_t length,
                                  pl_nf_address *out_address) {
    pl_nf_address result;
    pl_nf_status status = pl_nf_address_validate(base);
    if (status != PL_NF_OK || out_address == NULL || length == 0u)
        return PL_NF_INVALID_ARGUMENT;
    if (offset > base->length || length > base->length - offset ||
        offset > UINT64_MAX - base->value) {
        return PL_NF_OUT_OF_RANGE;
    }
    result = *base;
    result.value += offset;
    result.length = length;
    status = pl_nf_address_validate(&result);
    if (status == PL_NF_OK) *out_address = result;
    return status;
}

/* KLO SOP Any */

pl_nf_status pl_nf_layout_validate(const pl_nf_memory_layout *layout) {
    size_t index;
    if (layout == NULL || layout->size == 0u ||
        !is_power_of_two_u32(layout->alignment) ||
        (layout->size % layout->alignment) != 0u ||
        layout->field_count == 0u ||
        layout->field_count > PL_NF_MAX_LAYOUT_FIELDS ||
        layout->packed > 1u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < layout->field_count; ++index) {
        const pl_nf_layout_field *field = &layout->fields[index];
        uint64_t end = (uint64_t)field->offset + (uint64_t)field->size;
        size_t other;
        if (field->size == 0u || !is_power_of_two_u32(field->alignment) ||
            end > layout->size) {
            return PL_NF_OUT_OF_RANGE;
        }
        if (layout->packed == 0u &&
            ((field->offset % field->alignment) != 0u ||
             field->alignment > layout->alignment)) {
            return PL_NF_INVALID_ARGUMENT;
        }
        for (other = index + 1u; other < layout->field_count; ++other) {
            const pl_nf_layout_field *candidate = &layout->fields[other];
            uint64_t candidate_end =
                (uint64_t)candidate->offset + (uint64_t)candidate->size;
            if ((uint64_t)field->offset < candidate_end &&
                (uint64_t)candidate->offset < end) {
                return PL_NF_OVERLAP;
            }
        }
    }
    return PL_NF_OK;
}

/* F SUPREME Some */

pl_nf_status pl_nf_dma_buffer_validate(const pl_nf_dma_buffer *buffer,
                                       const pl_ll_memory_map *memory_map) {
    uint32_t required_flags = PL_LL_REGION_DMA;
    uint64_t end;
    const pl_ll_memory_region *region;
    pl_nf_status status;
    if (buffer == NULL || memory_map_validate(memory_map) != PL_NF_OK ||
        buffer->direction < PL_NF_DMA_TO_DEVICE ||
        buffer->direction > PL_NF_DMA_BIDIRECTIONAL ||
        !is_power_of_two_u32(buffer->alignment) ||
        (buffer->boundary != 0u &&
         !is_power_of_two_u32(buffer->boundary))) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_nf_address_validate(&buffer->address);
    if (status != PL_NF_OK) return status;
    if (buffer->address.space != PL_NF_ADDRESS_PHYSICAL ||
        buffer->address.address_bits != memory_map->address_bits ||
        buffer->length == 0u || buffer->capacity < buffer->length ||
        buffer->capacity > buffer->address.length ||
        (buffer->address.value % buffer->alignment) != 0u ||
        !range_end_u64(buffer->address.value, buffer->length, &end)) {
        return PL_NF_OUT_OF_RANGE;
    }
    if (buffer->direction == PL_NF_DMA_TO_DEVICE ||
        buffer->direction == PL_NF_DMA_BIDIRECTIONAL) {
        required_flags |= PL_LL_REGION_READ;
    }
    if (buffer->direction == PL_NF_DMA_FROM_DEVICE ||
        buffer->direction == PL_NF_DMA_BIDIRECTIONAL) {
        required_flags |= PL_LL_REGION_WRITE;
    }
    region = pl_ll_memory_map_find(memory_map, buffer->address.value,
                                   buffer->capacity, required_flags);
    if (region == NULL || (region->flags & PL_LL_REGION_DEVICE) != 0u)
        return PL_NF_PERMISSION_DENIED;
    if (buffer->boundary != 0u) {
        uint64_t mask = (uint64_t)buffer->boundary - 1u;
        if ((buffer->address.value & ~mask) != ((end - 1u) & ~mask))
            return PL_NF_OUT_OF_RANGE;
    }
    return PL_NF_OK;
}

/* RETRY SUPRA Another */

pl_nf_status pl_nf_retry_policy_validate(const pl_nf_retry_policy *policy) {
    if (policy == NULL || policy->max_attempts == 0u ||
        policy->max_attempts > PL_NF_MAX_RETRY_ATTEMPTS ||
        policy->multiplier == 0u ||
        policy->max_delay_ticks < policy->initial_delay_ticks) {
        return PL_NF_INVALID_ARGUMENT;
    }
    return PL_NF_OK;
}

pl_nf_status pl_nf_retry_delay(const pl_nf_retry_policy *policy,
                               uint32_t failed_attempt_index,
                               uint64_t *out_delay_ticks) {
    uint64_t delay;
    uint32_t index;
    pl_nf_status status = pl_nf_retry_policy_validate(policy);
    if (status != PL_NF_OK || out_delay_ticks == NULL)
        return PL_NF_INVALID_ARGUMENT;
    if (failed_attempt_index >= policy->max_attempts)
        return PL_NF_OUT_OF_RANGE;
    delay = policy->initial_delay_ticks;
    for (index = 0u; index < failed_attempt_index; ++index) {
        if (delay >= policy->max_delay_ticks ||
            (policy->multiplier != 0u &&
             delay > policy->max_delay_ticks / policy->multiplier)) {
            delay = policy->max_delay_ticks;
            break;
        }
        delay *= policy->multiplier;
    }
    if (delay > policy->max_delay_ticks) delay = policy->max_delay_ticks;
    *out_delay_ticks = delay;
    return PL_NF_OK;
}

/* RETURN GOD Certain */

pl_nf_status pl_nf_result_validate(const pl_nf_operation_result *result) {
    if (result == NULL || result->version != PL_NF_ABI_VERSION ||
        result->status < PL_NF_OK || result->status > PL_NF_STALE_GENERATION ||
        (result->flags & ~PL_NF_RESULT_PARTIAL_ALLOWED) != 0u ||
        result->completed > result->requested) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (result->status == PL_NF_OK && result->completed != result->requested)
        return PL_NF_INVALID_STATE;
    if (result->status != PL_NF_OK && result->completed != 0u &&
        (result->flags & PL_NF_RESULT_PARTIAL_ALLOWED) == 0u) {
        return PL_NF_INVALID_STATE;
    }
    return PL_NF_OK;
}

/* OBSESSION BOG Specific and TU CONN Atypical */

static int cpu_register_valid(pl_nf_cpu_register reg) {
    return reg >= PL_NF_REGISTER_CR0 && reg <= PL_NF_REGISTER_RFLAGS;
}

pl_nf_status pl_nf_cpu_register_read(const pl_nf_cpu_backend *backend,
                                     const pl_nf_capability_set *capabilities,
                                     pl_nf_cpu_register reg,
                                     uint64_t *out_value) {
    uint64_t value = 0u;
    pl_nf_status status;
    if (backend == NULL || backend->read_register == NULL ||
        !cpu_register_valid(reg) || out_value == NULL) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_nf_capability_check(capabilities, PL_NF_CAP_CPU_REGISTER_READ);
    if (status != PL_NF_OK) return status;
    if (backend->read_register(backend->context, reg, &value) != 0)
        return PL_NF_BACKEND_ERROR;
    *out_value = value;
    return PL_NF_OK;
}

pl_nf_status pl_nf_cpu_register_write(const pl_nf_cpu_backend *backend,
                                      const pl_nf_capability_set *capabilities,
                                      pl_nf_cpu_register reg, uint64_t value) {
    pl_nf_status status;
    if (backend == NULL || backend->write_register == NULL ||
        !cpu_register_valid(reg)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_nf_capability_check(capabilities, PL_NF_CAP_CPU_REGISTER_WRITE);
    if (status != PL_NF_OK) return status;
    return backend->write_register(backend->context, reg, value) == 0
        ? PL_NF_OK : PL_NF_BACKEND_ERROR;
}

pl_nf_status pl_nf_instruction_execute(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       pl_nf_instruction instruction,
                                       uint64_t operand0, uint64_t operand1,
                                       uint64_t *out_value) {
    uint64_t value = 0u;
    uint64_t required;
    pl_nf_status status;
    if (backend == NULL || backend->execute_instruction == NULL ||
        instruction < PL_NF_INSN_CLI || instruction > PL_NF_INSN_LFENCE)
        return PL_NF_INVALID_ARGUMENT;
    switch (instruction) {
        case PL_NF_INSN_CLI:
        case PL_NF_INSN_STI:
        case PL_NF_INSN_HLT:
        case PL_NF_INSN_INVLPG:
            required = PL_NF_CAP_PRIVILEGED_INSTRUCTION;
            break;
        case PL_NF_INSN_MFENCE:
        case PL_NF_INSN_SFENCE:
        case PL_NF_INSN_LFENCE:
            required = PL_NF_CAP_CPU_FENCE;
            break;
        default:
            required = PL_NF_CAP_CPU_INTRINSIC;
            break;
    }
    status = pl_nf_capability_check(capabilities, required);
    if (status != PL_NF_OK) return status;
    if (backend->execute_instruction(backend->context, instruction,
                                     operand0, operand1, &value) != 0) {
        return PL_NF_BACKEND_ERROR;
    }
    if (out_value != NULL) *out_value = value;
    return PL_NF_OK;
}


pl_nf_status pl_nf_cpu_context_capture(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       pl_nf_cpu_context *out_context) {
    pl_nf_cpu_context context;
    pl_nf_status status;
    if (backend == NULL || backend->capture_context == NULL ||
        out_context == NULL) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_nf_capability_check(capabilities, PL_NF_CAP_CONTEXT_SAVE);
    if (status != PL_NF_OK) return status;
    memset(&context, 0, sizeof(context));
    if (backend->capture_context(backend->context, &context) != 0)
        return PL_NF_BACKEND_ERROR;
    if (context.version != PL_NF_ABI_VERSION) return PL_NF_INVALID_STATE;
    *out_context = context;
    return PL_NF_OK;
}

pl_nf_status pl_nf_cpu_context_restore(const pl_nf_cpu_backend *backend,
                                       const pl_nf_capability_set *capabilities,
                                       const pl_nf_cpu_context *cpu_context) {
    pl_nf_status status;
    if (backend == NULL || backend->restore_context == NULL ||
        cpu_context == NULL || cpu_context->version != PL_NF_ABI_VERSION) {
        return PL_NF_INVALID_ARGUMENT;
    }
    status = pl_nf_capability_check(capabilities, PL_NF_CAP_CONTEXT_RESTORE);
    if (status != PL_NF_OK) return status;
    return backend->restore_context(backend->context, cpu_context) == 0
        ? PL_NF_OK : PL_NF_BACKEND_ERROR;
}

static int asm_architecture_matches(const char *architecture,
                                    uint8_t target_word_bits) {
    if (target_word_bits == 32u)
        return strcmp(architecture, "x86") == 0 ||
               strcmp(architecture, "arm") == 0 ||
               strcmp(architecture, "riscv32") == 0;
    if (target_word_bits == 64u)
        return strcmp(architecture, "x86_64") == 0 ||
               strcmp(architecture, "aarch64") == 0 ||
               strcmp(architecture, "riscv64") == 0;
    return 0;
}

pl_nf_status pl_nf_asm_contract_validate(const pl_nf_asm_contract *contract,
                                         uint8_t target_word_bits) {
    size_t index;
    if (contract == NULL ||
        !fixed_string_valid(contract->architecture,
                            sizeof(contract->architecture), 1) ||
        !fixed_string_valid(contract->template_text,
                            sizeof(contract->template_text), 1) ||
        (target_word_bits != 32u && target_word_bits != 64u) ||
        !asm_architecture_matches(contract->architecture, target_word_bits) ||
        contract->operand_count > PL_NF_MAX_ASM_OPERANDS ||
        contract->is_volatile > 1u || contract->memory_clobber > 1u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < contract->operand_count; ++index) {
        const pl_nf_asm_operand *operand = &contract->operands[index];
        size_t other;
        char first;
        if (!is_power_of_two_u32(operand->width_bytes) ||
            operand->width_bytes > 64u ||
            operand->kind < PL_NF_ASM_INPUT ||
            operand->kind > PL_NF_ASM_INOUT ||
            !fixed_string_valid(operand->constraint,
                                sizeof(operand->constraint), 1)) {
            return PL_NF_INVALID_ARGUMENT;
        }
        first = operand->constraint[0];
        if ((operand->kind == PL_NF_ASM_INPUT && (first == '=' || first == '+')) ||
            (operand->kind == PL_NF_ASM_OUTPUT && first != '=') ||
            (operand->kind == PL_NF_ASM_INOUT && first != '+')) {
            return PL_NF_INVALID_ARGUMENT;
        }
        for (other = index + 1u; other < contract->operand_count; ++other) {
            if (operand->index == contract->operands[other].index)
                return PL_NF_OVERLAP;
        }
    }
    return PL_NF_OK;
}

pl_nf_status pl_nf_asm_contract_authorize(
    const pl_nf_asm_contract *contract,
    const pl_nf_capability_set *capabilities,
    uint8_t target_word_bits) {
    pl_nf_status status = pl_nf_asm_contract_validate(contract, target_word_bits);
    if (status != PL_NF_OK) return status;
    return pl_nf_capability_check(capabilities, PL_NF_CAP_INLINE_ASM);
}

/* PLAGUE LEVEL Individual */

pl_nf_status pl_nf_mmio_register_validate(const pl_nf_mmio_register *reg,
                                          const pl_ll_memory_map *memory_map) {
    uint32_t required = PL_LL_REGION_DEVICE;
    uint64_t mask;
    if (reg == NULL || memory_map_validate(memory_map) != PL_NF_OK ||
        (reg->width_bytes != 1u && reg->width_bytes != 2u &&
         reg->width_bytes != 4u && reg->width_bytes != 8u) ||
        (reg->flags & ~PL_NF_KNOWN_REGISTER_FLAGS) != 0u ||
        (reg->flags & (PL_NF_REGISTER_READ | PL_NF_REGISTER_WRITE)) == 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (pl_nf_address_validate(&reg->address) != PL_NF_OK ||
        reg->address.space != PL_NF_ADDRESS_MMIO ||
        reg->address.length < reg->width_bytes ||
        (reg->address.value % reg->width_bytes) != 0u ||
        reg->address.address_bits != memory_map->address_bits) {
        return PL_NF_OUT_OF_RANGE;
    }
    mask = width_mask(reg->width_bytes);
    if ((reg->readable_mask & ~mask) != 0u ||
        (reg->writable_mask & ~mask) != 0u ||
        ((reg->flags & PL_NF_REGISTER_READ) == 0u &&
         reg->readable_mask != 0u) ||
        ((reg->flags & PL_NF_REGISTER_WRITE) == 0u &&
         reg->writable_mask != 0u) ||
        ((reg->flags & PL_NF_REGISTER_READ_SIDE_EFFECT) != 0u &&
         (reg->flags & PL_NF_REGISTER_READ) == 0u) ||
        ((reg->flags & PL_NF_REGISTER_WRITE_SIDE_EFFECT) != 0u &&
         (reg->flags & PL_NF_REGISTER_WRITE) == 0u)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if ((reg->flags & PL_NF_REGISTER_READ) != 0u) required |= PL_LL_REGION_READ;
    if ((reg->flags & PL_NF_REGISTER_WRITE) != 0u) required |= PL_LL_REGION_WRITE;
    return pl_ll_memory_map_find(memory_map, reg->address.value,
                                 reg->width_bytes, required) != NULL
        ? PL_NF_OK : PL_NF_PERMISSION_DENIED;
}

pl_nf_status pl_nf_mmio_register_read(pl_ll_bus *bus,
                                      const pl_nf_mmio_register *reg,
                                      const pl_nf_capability_set *capabilities,
                                      uint64_t *out_value) {
    uint64_t value = 0u;
    pl_nf_status status;
    if (bus == NULL || reg == NULL || out_value == NULL ||
        (reg->flags & PL_NF_REGISTER_READ) == 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if ((reg->flags & PL_NF_REGISTER_READ_SIDE_EFFECT) != 0u) {
        status = pl_nf_capability_check(capabilities,
                                        PL_NF_CAP_MMIO_SIDE_EFFECT);
        if (status != PL_NF_OK) return status;
    }
    status = pl_nf_mmio_register_validate(reg, bus->memory_map);
    if (status != PL_NF_OK) return status;
    status = map_low_level_status(pl_ll_bus_read(bus, reg->address.value,
                                                  reg->width_bytes, &value));
    if (status != PL_NF_OK) return status;
    *out_value = value & reg->readable_mask;
    return PL_NF_OK;
}

pl_nf_status pl_nf_mmio_register_write(pl_ll_bus *bus,
                                       const pl_nf_mmio_register *reg,
                                       const pl_nf_capability_set *capabilities,
                                       uint64_t value) {
    pl_nf_status status;
    if (bus == NULL || reg == NULL ||
        (reg->flags & PL_NF_REGISTER_WRITE) == 0u ||
        (value & ~reg->writable_mask) != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if ((reg->flags & PL_NF_REGISTER_WRITE_SIDE_EFFECT) != 0u) {
        status = pl_nf_capability_check(capabilities,
                                        PL_NF_CAP_MMIO_SIDE_EFFECT);
        if (status != PL_NF_OK) return status;
    }
    status = pl_nf_mmio_register_validate(reg, bus->memory_map);
    if (status != PL_NF_OK) return status;
    status = map_low_level_status(pl_ll_bus_write(bus, reg->address.value,
                                                   reg->width_bytes, value));
    return status;
}

/* VER JUDO Particular */

void pl_nf_trap_registry_init(pl_nf_trap_registry *registry) {
    if (registry == NULL) return;
    memset(registry, 0, sizeof(*registry));
}

pl_nf_status pl_nf_trap_register(pl_nf_trap_registry *registry,
                                 uint32_t vector, pl_nf_trap_kind kind,
                                 uint32_t flags, pl_nf_trap_handler handler,
                                 void *context) {
    size_t index;
    if (registry == NULL || registry->count > PL_NF_MAX_TRAPS ||
        (kind != PL_NF_TRAP_IRQ && kind != PL_NF_TRAP_EXCEPTION) ||
        (flags & ~PL_NF_KNOWN_TRAP_FLAGS) != 0u ||
        (flags & PL_NF_TRAP_REQUIRED_FLAGS) != PL_NF_TRAP_REQUIRED_FLAGS ||
        handler == NULL) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < registry->count; ++index) {
        if (registry->entries[index].vector == vector &&
            registry->entries[index].kind == kind) {
            return PL_NF_OVERLAP;
        }
    }
    if (registry->count >= PL_NF_MAX_TRAPS) return PL_NF_CAPACITY_EXCEEDED;
    registry->entries[registry->count].vector = vector;
    registry->entries[registry->count].kind = kind;
    registry->entries[registry->count].flags = flags;
    registry->entries[registry->count].handler = handler;
    registry->entries[registry->count].context = context;
    ++registry->count;
    return PL_NF_OK;
}

pl_nf_status pl_nf_trap_dispatch(const pl_nf_trap_registry *registry,
                                 const pl_nf_capability_set *capabilities,
                                 uint32_t vector, pl_nf_trap_kind kind,
                                 pl_nf_trap_result *out_result) {
    size_t index;
    uint64_t required;
    pl_nf_status status;
    if (registry == NULL || out_result == NULL ||
        registry->count > PL_NF_MAX_TRAPS ||
        (kind != PL_NF_TRAP_IRQ && kind != PL_NF_TRAP_EXCEPTION)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    required = kind == PL_NF_TRAP_IRQ ? PL_NF_CAP_IRQ_DISPATCH
                                       : PL_NF_CAP_EXCEPTION_DISPATCH;
    status = pl_nf_capability_check(capabilities, required);
    if (status != PL_NF_OK) return status;
    for (index = 0u; index < registry->count; ++index) {
        const pl_nf_trap_entry *entry = &registry->entries[index];
        if (entry->vector == vector && entry->kind == kind) {
            pl_nf_trap_result result;
            if (entry->handler == NULL ||
                (entry->flags & ~PL_NF_KNOWN_TRAP_FLAGS) != 0u ||
                (entry->flags & PL_NF_TRAP_REQUIRED_FLAGS) !=
                    PL_NF_TRAP_REQUIRED_FLAGS) {
                return PL_NF_INVALID_STATE;
            }
            result = entry->handler(vector, entry->context);
            if (result < PL_NF_TRAP_UNHANDLED ||
                result > PL_NF_TRAP_DEFERRED) return PL_NF_INVALID_STATE;
            *out_result = result;
            return PL_NF_OK;
        }
    }
    return PL_NF_NOT_FOUND;
}

/* DER JUSTICE Sole */

void pl_nf_lease_table_init(pl_nf_lease_table *table) {
    if (table == NULL) return;
    memset(table, 0, sizeof(*table));
}

static pl_nf_lease *find_lease(pl_nf_lease_table *table,
                               uint64_t resource_id) {
    size_t index;
    for (index = 0u; index < table->count; ++index) {
        if (table->leases[index].resource_id == resource_id)
            return &table->leases[index];
    }
    return NULL;
}

pl_nf_status pl_nf_lease_claim(pl_nf_lease_table *table, uint64_t resource_id,
                               uint64_t owner_id, uint32_t *out_generation) {
    pl_nf_lease *lease;
    if (table == NULL || resource_id == 0u || owner_id == 0u ||
        out_generation == NULL || table->count > PL_NF_MAX_LEASES) {
        return PL_NF_INVALID_ARGUMENT;
    }
    lease = find_lease(table, resource_id);
    if (lease != NULL) {
        if (lease->active != 0u) return PL_NF_OVERLAP;
        if (lease->generation == UINT32_MAX) return PL_NF_OUT_OF_RANGE;
        lease->owner_id = owner_id;
        ++lease->generation;
        lease->active = 1u;
        *out_generation = lease->generation;
        return PL_NF_OK;
    }
    if (table->count >= PL_NF_MAX_LEASES) return PL_NF_CAPACITY_EXCEEDED;
    lease = &table->leases[table->count++];
    lease->resource_id = resource_id;
    lease->owner_id = owner_id;
    lease->generation = 1u;
    lease->active = 1u;
    *out_generation = lease->generation;
    return PL_NF_OK;
}

pl_nf_status pl_nf_lease_transfer(pl_nf_lease_table *table,
                                  uint64_t resource_id, uint64_t current_owner,
                                  uint32_t expected_generation,
                                  uint64_t next_owner,
                                  uint32_t *out_generation) {
    pl_nf_lease *lease;
    if (table == NULL || table->count > PL_NF_MAX_LEASES ||
        current_owner == 0u || next_owner == 0u ||
        current_owner == next_owner || out_generation == NULL) {
        return PL_NF_INVALID_ARGUMENT;
    }
    lease = find_lease(table, resource_id);
    if (lease == NULL || lease->active == 0u) return PL_NF_NOT_FOUND;
    if (lease->owner_id != current_owner) return PL_NF_PERMISSION_DENIED;
    if (lease->generation != expected_generation)
        return PL_NF_STALE_GENERATION;
    if (lease->generation == UINT32_MAX) return PL_NF_OUT_OF_RANGE;
    lease->owner_id = next_owner;
    ++lease->generation;
    *out_generation = lease->generation;
    return PL_NF_OK;
}

pl_nf_status pl_nf_lease_release(pl_nf_lease_table *table,
                                 uint64_t resource_id, uint64_t owner_id,
                                 uint32_t expected_generation) {
    pl_nf_lease *lease;
    if (table == NULL || table->count > PL_NF_MAX_LEASES || owner_id == 0u)
        return PL_NF_INVALID_ARGUMENT;
    lease = find_lease(table, resource_id);
    if (lease == NULL || lease->active == 0u) return PL_NF_NOT_FOUND;
    if (lease->owner_id != owner_id) return PL_NF_PERMISSION_DENIED;
    if (lease->generation != expected_generation)
        return PL_NF_STALE_GENERATION;
    lease->active = 0u;
    lease->owner_id = 0u;
    return PL_NF_OK;
}

/* DIR SERUM Individualized */

static int map_memory_order(pl_nf_memory_order order, pl_atomic_memory_order *out_order) {
    if (out_order == NULL) return 0;
    switch (order) {
        case PL_NF_ORDER_RELAXED: *out_order = PL_ATOMIC_ORDER_RELAXED; return 1;
        case PL_NF_ORDER_CONSUME: *out_order = PL_ATOMIC_ORDER_CONSUME; return 1;
        case PL_NF_ORDER_ACQUIRE: *out_order = PL_ATOMIC_ORDER_ACQUIRE; return 1;
        case PL_NF_ORDER_RELEASE: *out_order = PL_ATOMIC_ORDER_RELEASE; return 1;
        case PL_NF_ORDER_ACQ_REL: *out_order = PL_ATOMIC_ORDER_ACQ_REL; return 1;
        case PL_NF_ORDER_SEQ_CST: *out_order = PL_ATOMIC_ORDER_SEQ_CST; return 1;
        default: return 0;
    }
}

static int load_order_valid(pl_nf_memory_order order) {
    return order == PL_NF_ORDER_RELAXED || order == PL_NF_ORDER_CONSUME ||
           order == PL_NF_ORDER_ACQUIRE || order == PL_NF_ORDER_SEQ_CST;
}

static int store_order_valid(pl_nf_memory_order order) {
    return order == PL_NF_ORDER_RELAXED || order == PL_NF_ORDER_RELEASE ||
           order == PL_NF_ORDER_SEQ_CST;
}

static int failure_order_valid(pl_nf_memory_order success,
                               pl_nf_memory_order failure) {
    switch (success) {
        case PL_NF_ORDER_RELAXED:
        case PL_NF_ORDER_RELEASE:
            return failure == PL_NF_ORDER_RELAXED;
        case PL_NF_ORDER_CONSUME:
            return failure == PL_NF_ORDER_RELAXED ||
                   failure == PL_NF_ORDER_CONSUME;
        case PL_NF_ORDER_ACQUIRE:
        case PL_NF_ORDER_ACQ_REL:
            return failure == PL_NF_ORDER_RELAXED ||
                   failure == PL_NF_ORDER_CONSUME ||
                   failure == PL_NF_ORDER_ACQUIRE;
        case PL_NF_ORDER_SEQ_CST:
            return failure == PL_NF_ORDER_RELAXED ||
                   failure == PL_NF_ORDER_CONSUME ||
                   failure == PL_NF_ORDER_ACQUIRE ||
                   failure == PL_NF_ORDER_SEQ_CST;
        default:
            return 0;
    }
}

void pl_nf_atomic_init(pl_nf_atomic_u64 *value, uint64_t initial) {
    if (value == NULL) return;
    pl_atomic_u64_init(&value->value, initial);
}

pl_nf_status pl_nf_atomic_load(const pl_nf_atomic_u64 *value,
                               pl_nf_memory_order order, uint64_t *out_value) {
    pl_atomic_memory_order native_order;
    if (value == NULL || out_value == NULL || !load_order_valid(order) ||
        !map_memory_order(order, &native_order)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    *out_value = pl_atomic_u64_load(&value->value, native_order);
    return PL_NF_OK;
}

pl_nf_status pl_nf_atomic_store(pl_nf_atomic_u64 *value, uint64_t desired,
                                pl_nf_memory_order order) {
    pl_atomic_memory_order native_order;
    if (value == NULL || !store_order_valid(order) ||
        !map_memory_order(order, &native_order)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    pl_atomic_u64_store(&value->value, desired, native_order);
    return PL_NF_OK;
}

pl_nf_status pl_nf_atomic_fetch_add(pl_nf_atomic_u64 *value, uint64_t amount,
                                    pl_nf_memory_order order,
                                    uint64_t *out_previous) {
    pl_atomic_memory_order native_order;
    if (value == NULL || out_previous == NULL ||
        !map_memory_order(order, &native_order)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    *out_previous = pl_atomic_u64_fetch_add(&value->value, amount, native_order);
    return PL_NF_OK;
}

pl_nf_status pl_nf_atomic_compare_exchange(pl_nf_atomic_u64 *value,
                                           uint64_t *expected,
                                           uint64_t desired,
                                           pl_nf_memory_order success_order,
                                           pl_nf_memory_order failure_order,
                                           int *out_exchanged) {
    pl_atomic_memory_order native_success;
    pl_atomic_memory_order native_failure;
    int exchanged;
    if (value == NULL || expected == NULL || out_exchanged == NULL ||
        !map_memory_order(success_order, &native_success) ||
        !map_memory_order(failure_order, &native_failure) ||
        !failure_order_valid(success_order, failure_order)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    exchanged = pl_atomic_u64_compare_exchange(
        &value->value, expected, desired, native_success, native_failure);
    *out_exchanged = exchanged;
    return PL_NF_OK;
}

/* TYP SR Singular */

pl_nf_status pl_nf_abi_validate(const pl_nf_abi *abi,
                                const pl_ll_target *target) {
    if (abi == NULL || !pl_ll_target_validate(target) ||
        abi->version != PL_NF_ABI_VERSION ||
        abi->pointer_bits != target->word_bits ||
        abi->size_t_bits != target->word_bits ||
        abi->byte_order != (pl_ll_byte_order)target->byte_order ||
        abi->calling_convention < PL_NF_CALL_C ||
        abi->calling_convention > PL_NF_CALL_DABI64 ||
        !is_power_of_two_u32(abi->stack_alignment) ||
        abi->stack_alignment < (uint16_t)(abi->pointer_bits / 8u) ||
        abi->stack_alignment > 4096u || abi->red_zone_bytes > 256u ||
        abi->exceptions_enabled > 1u || abi->runtime_required > 1u ||
        abi->variadic_supported > 1u || abi->reserved != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if ((abi->calling_convention == PL_NF_CALL_SYSV_AMD64 ||
         abi->calling_convention == PL_NF_CALL_WIN64 ||
         abi->calling_convention == PL_NF_CALL_AAPCS64 ||
         abi->calling_convention == PL_NF_CALL_DABI64) &&
        abi->pointer_bits != 64u) {
        return PL_NF_UNSUPPORTED;
    }
    if (abi->calling_convention == PL_NF_CALL_WIN64 &&
        abi->red_zone_bytes != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    return PL_NF_OK;
}

/* Linker section descriptions are checked, not applied to a binary. */

#define PL_NF_SECTION_KNOWN ((UINT32_C(1) << 5) - 1u)

pl_nf_status pl_nf_section_validate(const pl_nf_section *section) {
    uint32_t flags;
    if (section == NULL || !fixed_string_valid(section->name,
                                                sizeof(section->name), 1) ||
        !is_power_of_two_u32(section->alignment) ||
        section->address.space != PL_NF_ADDRESS_PHYSICAL ||
        pl_nf_address_validate(&section->address) != PL_NF_OK ||
        section->size == 0u || section->size > section->address.length) {
        return PL_NF_INVALID_ARGUMENT;
    }
    flags = section->flags;
    if (flags == 0u || (flags & ~PL_NF_SECTION_KNOWN) != 0u ||
        (flags & (PL_NF_SECTION_ALLOC | PL_NF_SECTION_READ)) !=
            (PL_NF_SECTION_ALLOC | PL_NF_SECTION_READ) ||
        (flags & (PL_NF_SECTION_WRITE | PL_NF_SECTION_EXECUTE)) ==
            (PL_NF_SECTION_WRITE | PL_NF_SECTION_EXECUTE) ||
        (section->address.value % section->alignment) != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if ((flags & PL_NF_SECTION_NOBITS) != 0u &&
        (flags & PL_NF_SECTION_EXECUTE) != 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (strcmp(section->name, ".boot") == 0 ||
        strcmp(section->name, ".text") == 0 ||
        strcmp(section->name, ".init") == 0 ||
        strcmp(section->name, ".init.text") == 0 ||
        strcmp(section->name, ".irq") == 0) {
        if ((flags & PL_NF_SECTION_EXECUTE) == 0u ||
            (flags & PL_NF_SECTION_WRITE) != 0u) return PL_NF_INVALID_ARGUMENT;
    } else if (strcmp(section->name, ".rodata") == 0) {
        if ((flags & PL_NF_SECTION_READ) == 0u ||
            (flags & (PL_NF_SECTION_WRITE | PL_NF_SECTION_EXECUTE)) != 0u)
            return PL_NF_INVALID_ARGUMENT;
    } else if (strcmp(section->name, ".data") == 0 ||
               strcmp(section->name, ".bss") == 0 ||
               strcmp(section->name, ".dma_buffer") == 0 ||
               strcmp(section->name, ".percpu") == 0 ||
               strcmp(section->name, ".stack") == 0) {
        if ((flags & PL_NF_SECTION_WRITE) == 0u ||
            (flags & PL_NF_SECTION_EXECUTE) != 0u)
            return PL_NF_INVALID_ARGUMENT;
        if (strcmp(section->name, ".bss") == 0 &&
            (flags & PL_NF_SECTION_NOBITS) == 0u)
            return PL_NF_INVALID_ARGUMENT;
    } else {
        return PL_NF_UNSUPPORTED;
    }
    return PL_NF_OK;
}

/* VA CONNECTIVE Distinct */

pl_nf_status pl_nf_device_identity_validate(
    const pl_nf_device_identity *identity) {
    if (identity == NULL || identity->class_code > UINT32_C(0x00FFFFFF) ||
        identity->bus < PL_NF_DEVICE_PCI ||
        identity->bus > PL_NF_DEVICE_PLATFORM) {
        return PL_NF_INVALID_ARGUMENT;
    }
    switch (identity->bus) {
        case PL_NF_DEVICE_PCI:
            if (identity->vendor_id == 0u || identity->vendor_id == UINT16_MAX ||
                identity->device_id == 0u || identity->device_id == UINT16_MAX ||
                identity->device_number > 31u ||
                identity->function_number > 7u ||
                fixed_string_valid(identity->hardware_id,
                                   sizeof(identity->hardware_id), 0) == 0)
                return PL_NF_INVALID_ARGUMENT;
            return PL_NF_OK;
        case PL_NF_DEVICE_USB:
            if (identity->vendor_id == 0u || identity->vendor_id == UINT16_MAX ||
                identity->device_id == 0u || identity->device_id == UINT16_MAX)
                return PL_NF_INVALID_ARGUMENT;
            return PL_NF_OK;
        case PL_NF_DEVICE_ACPI:
        case PL_NF_DEVICE_PLATFORM:
            return fixed_string_valid(identity->hardware_id,
                                       sizeof(identity->hardware_id), 1)
                ? PL_NF_OK : PL_NF_INVALID_ARGUMENT;
        default:
            return PL_NF_INVALID_ARGUMENT;
    }
}

/* VQ ASSAULT Standalone */

pl_nf_status pl_nf_freestanding_validate(
    const pl_nf_freestanding_profile *profile, int strict) {
    if (profile == NULL || (strict != 0 && strict != 1) ||
        (profile->flags & ~PL_NF_KNOWN_FREESTANDING_FLAGS) != 0u ||
        !fixed_string_valid(profile->entrypoint,
                            sizeof(profile->entrypoint), 1) ||
        profile->stack_bytes == 0u) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (strict != 0 && profile->flags != 0u)
        return PL_NF_UNSUPPORTED;
    return PL_NF_OK;
}

/* BAMOND TROUBLE Independent */

pl_nf_status pl_nf_per_cpu_init(pl_nf_per_cpu_store *store,
                                const pl_nf_topology *topology) {
    size_t index;
    pl_nf_status status;
    if (store == NULL || topology == NULL) return PL_NF_INVALID_ARGUMENT;
    status = pl_nf_topology_validate(topology, (uint32_t)topology->count);
    if (status != PL_NF_OK) return status;
    memset(store, 0, sizeof(*store));
    store->count = topology->count;
    for (index = 0u; index < topology->count; ++index) {
        store->entries[index].logical_id = topology->cpus[index].logical_id;
        store->entries[index].state = (uint32_t)topology->cpus[index].state;
    }
    return PL_NF_OK;
}

pl_nf_status pl_nf_per_cpu_add(pl_nf_per_cpu_store *store,
                               uint32_t logical_id, size_t counter,
                               uint64_t amount, uint64_t *out_value) {
    size_t index;
    if (store == NULL || out_value == NULL ||
        store->count == 0u || store->count > PL_NF_MAX_CPUS ||
        counter >= PL_NF_PER_CPU_COUNTERS) {
        return PL_NF_INVALID_ARGUMENT;
    }
    for (index = 0u; index < store->count; ++index) {
        pl_nf_per_cpu_entry *entry = &store->entries[index];
        if (entry->logical_id == logical_id) {
            if (entry->state != PL_NF_CPU_ONLINE) return PL_NF_INVALID_STATE;
            if (amount > UINT64_MAX - entry->counters[counter])
                return PL_NF_OUT_OF_RANGE;
            entry->counters[counter] += amount;
            *out_value = entry->counters[counter];
            return PL_NF_OK;
        }
    }
    return PL_NF_NOT_FOUND;
}

/* FEL FIRE Unspecified */

pl_nf_status pl_nf_feature_observation_validate(
    const pl_nf_feature_observation *observation) {
    if (observation == NULL ||
        !fixed_string_valid(observation->id, sizeof(observation->id), 1) ||
        observation->state < PL_NF_SUPPORT_UNKNOWN ||
        observation->state > PL_NF_SUPPORT_UNSUPPORTED ||
        observation->evidence < PL_NF_EVIDENCE_NONE ||
        observation->evidence > PL_NF_EVIDENCE_TEST ||
        !fixed_string_valid(observation->evidence_ref,
                            sizeof(observation->evidence_ref), 0)) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (observation->state == PL_NF_SUPPORT_UNKNOWN) {
        return observation->evidence == PL_NF_EVIDENCE_NONE &&
               observation->evidence_ref[0] == '\0'
            ? PL_NF_OK : PL_NF_INVALID_STATE;
    }
    return observation->evidence != PL_NF_EVIDENCE_NONE &&
           observation->evidence_ref[0] != '\0'
        ? PL_NF_OK : PL_NF_INVALID_STATE;
}

/* SYSTEM MAKER One-of-a-kind */

pl_nf_status pl_nf_system_profile_validate(const pl_nf_system_profile *profile,
                                            uint32_t *out_failure_mask) {
    uint32_t failures = 0u;
    size_t index;
    if (profile == NULL || out_failure_mask == NULL ||
        profile->version != PL_NF_ABI_VERSION) {
        return PL_NF_INVALID_ARGUMENT;
    }
    if (profile->target == NULL || !pl_ll_target_validate(profile->target))
        failures |= PL_NF_SYSTEM_FAIL_TARGET;
    if (profile->memory_map == NULL ||
        profile->target == NULL ||
        profile->memory_map->address_bits != profile->target->address_bits ||
        memory_map_validate(profile->memory_map) != PL_NF_OK) {
        failures |= PL_NF_SYSTEM_FAIL_MEMORY_MAP;
    }
    if (profile->topology == NULL || profile->target == NULL ||
        pl_nf_topology_validate(profile->topology,
            profile->target != NULL ? profile->target->cpu_count : 0u) != PL_NF_OK) {
        failures |= PL_NF_SYSTEM_FAIL_TOPOLOGY;
    }
    if (profile->abi == NULL || profile->target == NULL ||
        pl_nf_abi_validate(profile->abi, profile->target) != PL_NF_OK) {
        failures |= PL_NF_SYSTEM_FAIL_ABI;
    }
    if (pl_nf_capability_validate(profile->capabilities) != PL_NF_OK)
        failures |= PL_NF_SYSTEM_FAIL_CAPABILITIES;
    if (profile->freestanding == NULL ||
        pl_nf_freestanding_validate(profile->freestanding, 1) != PL_NF_OK) {
        failures |= PL_NF_SYSTEM_FAIL_FREESTANDING;
    }
    if (profile->feature_count > PL_NF_MAX_FEATURES ||
        (profile->feature_count != 0u && profile->features == NULL)) {
        failures |= PL_NF_SYSTEM_FAIL_FEATURES;
    } else {
        for (index = 0u; index < profile->feature_count; ++index) {
            size_t other;
            if (pl_nf_feature_observation_validate(&profile->features[index]) !=
                PL_NF_OK) {
                failures |= PL_NF_SYSTEM_FAIL_FEATURES;
                break;
            }
            for (other = index + 1u; other < profile->feature_count; ++other) {
                if (strcmp(profile->features[index].id,
                           profile->features[other].id) == 0) {
                    failures |= PL_NF_SYSTEM_FAIL_FEATURES;
                    break;
                }
            }
            if ((failures & PL_NF_SYSTEM_FAIL_FEATURES) != 0u) break;
        }
    }
    *out_failure_mask = failures;
    return failures == 0u ? PL_NF_OK : PL_NF_INVALID_STATE;
}
