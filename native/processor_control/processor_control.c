#include "dak/processor_control.h"


static int digest_equal(
    const uint8_t left[DAK_PROCESSOR_DIGEST_BYTES],
    const uint8_t right[DAK_PROCESSOR_DIGEST_BYTES]
) {
    uint8_t difference = 0U;
    for (size_t i = 0U; i < DAK_PROCESSOR_DIGEST_BYTES; ++i)
        difference = (uint8_t)(difference | (uint8_t)(left[i] ^ right[i]));
    return difference == 0U;
}

static void zero_bytes(void *destination, size_t size) {
    uint8_t *bytes = (uint8_t *)destination;
    for (size_t i = 0U; i < size; ++i) bytes[i] = 0U;
}

static void copy_bytes(void *destination, const void *source, size_t size) {
    uint8_t *output = (uint8_t *)destination;
    const uint8_t *input = (const uint8_t *)source;
    for (size_t i = 0U; i < size; ++i) output[i] = input[i];
}

static int digest_present(const uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES]) {
    uint8_t aggregate = 0U;
    for (size_t i = 0U; i < DAK_PROCESSOR_DIGEST_BYTES; ++i)
        aggregate = (uint8_t)(aggregate | digest[i]);
    return aggregate != 0U;
}

DakProcessorStatus dak_processor_topology_validate(
    const ReaperLogicalCpu *cpus, size_t cpu_count,
    const DakProcessorTopology *topology
) {
    if (topology == NULL || (cpu_count != 0U && cpus == NULL))
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (topology->logical_cpu_count == 0U ||
        topology->logical_cpu_count > DAK_PROCESSOR_MAX_LOGICAL_CPUS ||
        cpu_count != (size_t)topology->logical_cpu_count ||
        topology->generation == 0U)
        return DAK_PROCESSOR_INVALID_TOPOLOGY;

    uint64_t seen = 0U;
    uint32_t online = 0U;
    for (size_t i = 0U; i < cpu_count; ++i) {
        const ReaperLogicalCpu *cpu = &cpus[i];
        if (cpu->logical_id >= topology->logical_cpu_count ||
            cpu->generation != topology->generation ||
            cpu->state < REAPER_CPU_OFFLINE ||
            cpu->state > REAPER_CPU_FAILED)
            return DAK_PROCESSOR_STALE_GENERATION;
        const uint64_t bit = UINT64_C(1) << cpu->logical_id;
        if ((seen & bit) != 0U) return DAK_PROCESSOR_DUPLICATE_CPU;
        seen |= bit;
        if (cpu->state == REAPER_CPU_ONLINE) ++online;
    }

    const uint64_t expected =
        topology->logical_cpu_count == 64U
            ? UINT64_MAX
            : ((UINT64_C(1) << topology->logical_cpu_count) - UINT64_C(1));
    if (seen != expected || online != topology->online_cpu_count)
        return DAK_PROCESSOR_INVALID_TOPOLOGY;
    return DAK_PROCESSOR_OK;
}

int dak_processor_affinity_contains(uint64_t affinity_mask, uint32_t cpu_id) {
    if (cpu_id >= DAK_PROCESSOR_MAX_LOGICAL_CPUS) return 0;
    return (affinity_mask & (UINT64_C(1) << cpu_id)) != 0U;
}

DakProcessorStatus dak_processor_select_next(
    const DakProcessorThread *threads, size_t thread_count,
    uint32_t cpu_id, uint64_t after_thread_id, size_t *selected_index
) {
    if (selected_index == NULL || (thread_count != 0U && threads == NULL) ||
        cpu_id >= DAK_PROCESSOR_MAX_LOGICAL_CPUS) {
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    }
    *selected_index = SIZE_MAX;

    int32_t best_priority = INT32_MIN;
    for (size_t i = 0U; i < thread_count; ++i) {
        const DakProcessorThread *thread = &threads[i];
        if (thread->thread_id == 0U || thread->state != REAPER_THREAD_READY ||
            !dak_processor_affinity_contains(thread->affinity_mask, cpu_id))
            continue;
        if (thread->priority > best_priority) best_priority = thread->priority;
    }
    if (best_priority == INT32_MIN) return DAK_PROCESSOR_UNSUPPORTED;

    /* A current thread in the highest-priority class advances round-robin
       across that class. For a fresh/expired cursor, the earliest deadline
       wins; zero means no deadline and sorts after finite deadlines. */
    int cursor_in_class = 0;
    for (size_t i = 0U; i < thread_count; ++i) {
        const DakProcessorThread *thread = &threads[i];
        if (thread->thread_id == after_thread_id &&
            thread->state == REAPER_THREAD_READY &&
            dak_processor_affinity_contains(thread->affinity_mask, cpu_id) &&
            thread->priority == best_priority) {
            cursor_in_class = 1;
            break;
        }
    }

    size_t selected = SIZE_MAX;
    if (cursor_in_class) {
        uint64_t next_id = UINT64_MAX;
        uint64_t wrap_id = UINT64_MAX;
        for (size_t i = 0U; i < thread_count; ++i) {
            const DakProcessorThread *thread = &threads[i];
            if (thread->thread_id == 0U || thread->state != REAPER_THREAD_READY ||
                thread->priority != best_priority ||
                !dak_processor_affinity_contains(thread->affinity_mask, cpu_id))
                continue;
            if (thread->thread_id > after_thread_id) {
                if (thread->thread_id < next_id) {
                    next_id = thread->thread_id;
                    selected = i;
                }
            } else if (thread->thread_id < wrap_id) {
                wrap_id = thread->thread_id;
            }
        }
        if (selected == SIZE_MAX && wrap_id != UINT64_MAX) {
            for (size_t i = 0U; i < thread_count; ++i) {
                const DakProcessorThread *thread = &threads[i];
                if (thread->thread_id == wrap_id &&
                    thread->state == REAPER_THREAD_READY &&
                    thread->priority == best_priority &&
                    dak_processor_affinity_contains(thread->affinity_mask, cpu_id)) {
                    selected = i;
                    break;
                }
            }
        }
    } else {
        uint64_t best_deadline = UINT64_MAX;
        uint64_t best_id = UINT64_MAX;
        for (size_t i = 0U; i < thread_count; ++i) {
            const DakProcessorThread *thread = &threads[i];
            if (thread->thread_id == 0U || thread->state != REAPER_THREAD_READY ||
                thread->priority != best_priority ||
                !dak_processor_affinity_contains(thread->affinity_mask, cpu_id))
                continue;
            const uint64_t deadline = effective_deadline(thread->deadline_ns);
            if (deadline < best_deadline ||
                (deadline == best_deadline && thread->thread_id < best_id)) {
                best_deadline = deadline;
                best_id = thread->thread_id;
                selected = i;
            }
        }
    }

    if (selected == SIZE_MAX) return DAK_PROCESSOR_UNSUPPORTED;
    *selected_index = selected;
    return DAK_PROCESSOR_OK;
}

int dak_processor_thread_transition_valid(
    ReaperThreadState current, ReaperThreadState next
) {
    switch (current) {
    case REAPER_THREAD_CREATED:
        return next == REAPER_THREAD_READY;
    case REAPER_THREAD_READY:
        return next == REAPER_THREAD_RUNNING || next == REAPER_THREAD_ZOMBIE;
    case REAPER_THREAD_RUNNING:
        return next == REAPER_THREAD_READY || next == REAPER_THREAD_BLOCKED ||
               next == REAPER_THREAD_SLEEPING || next == REAPER_THREAD_ZOMBIE;
    case REAPER_THREAD_BLOCKED:
    case REAPER_THREAD_SLEEPING:
        return next == REAPER_THREAD_READY || next == REAPER_THREAD_ZOMBIE;
    case REAPER_THREAD_ZOMBIE:
    default:
        return 0;
    }
}

int dak_processor_core_offline_allowed(
    ReaperCpuState state, uint32_t runnable_threads,
    uint32_t active_interrupts, uint32_t held_locks,
    uint32_t dma_leases, uint32_t preempt_depth
) {
    return state == REAPER_CPU_DRAINING && runnable_threads == 0U &&
           active_interrupts == 0U && held_locks == 0U &&
           dma_leases == 0U && preempt_depth == 0U;
}

DakProcessorStatus dak_processor_ap_startup_validate(
    int bootstrap_ready, int local_controller_ready,
    int stack_ready, int gdt_ready, int idt_ready,
    int per_cpu_ready, int trampoline_ready
) {
    if (!bootstrap_ready || !local_controller_ready || !stack_ready ||
        !gdt_ready || !idt_ready || !per_cpu_ready || !trampoline_ready)
        return DAK_PROCESSOR_NOT_QUIESCENT;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_context_frame_validate(
    uintptr_t stack_base, size_t stack_size, uintptr_t saved_stack_pointer
) {
    if (stack_base == 0U || stack_size < 128U || saved_stack_pointer == 0U)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (stack_base > UINTPTR_MAX - stack_size)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    const uintptr_t stack_end = stack_base + stack_size;
    if ((saved_stack_pointer & (uintptr_t)0x07U) != 0U ||
        saved_stack_pointer < stack_base ||
        saved_stack_pointer > stack_end - 128U)
        return DAK_PROCESSOR_INVALID_TOPOLOGY;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_live_update_validate(
    const DakProcessorRevision *active,
    const DakProcessorRevision *candidate,
    const DakProcessorEvidence *evidence,
    int signature_valid, int abi_compatible,
    int safe_point, int quiescent, int rollback_ready
) {
    if (active == NULL || candidate == NULL || evidence == NULL)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (active->state != REAPER_REVISION_ACTIVE ||
        candidate->state != REAPER_REVISION_STAGED ||
        active->generation == UINT64_MAX ||
        candidate->generation != active->generation + UINT64_C(1) ||
        !digest_present(active->source_digest) ||
        !digest_present(candidate->source_digest))
        return DAK_PROCESSOR_INVALID_STATE;
    if (!abi_compatible || candidate->abi_major != active->abi_major)
        return DAK_PROCESSOR_INCOMPATIBLE_ABI;
    if (evidence->tests_total == 0U ||
        evidence->tests_passed != evidence->tests_total ||
        evidence->tests_failed != 0U ||
        evidence->coverage_basis_points > 10000U ||
        !digest_present(evidence->artifact_digest))
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    if (!digest_equal(candidate->source_digest, evidence->artifact_digest))
        return DAK_PROCESSOR_INVALID_EVIDENCE;
    if (!safe_point || !quiescent)
        return DAK_PROCESSOR_NOT_QUIESCENT;
    if (!rollback_ready || !signature_valid)
        return DAK_PROCESSOR_ACCESS_DENIED;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_power_request_validate(
    int request_in_range, int capability_granted, int native_adapter_ready
) {
    if (!request_in_range) return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (!capability_granted) return DAK_PROCESSOR_ACCESS_DENIED;
    if (!native_adapter_ready) return DAK_PROCESSOR_UNSUPPORTED;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_debug_session_validate(
    const DakProcessorDebugSession *session,
    uint32_t logical_cpu_count
) {
    if (session == NULL || logical_cpu_count == 0U ||
        logical_cpu_count > DAK_PROCESSOR_MAX_LOGICAL_CPUS)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (session->cpu_id >= logical_cpu_count || session->timeout_ms == 0U ||
        session->timeout_ms > 60000U || session->capture_limit == 0U ||
        session->capture_limit > 100000U)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if ((session->trace_enabled != 0U || session->single_step_enabled != 0U) &&
        (session->capabilities & UINT32_C(1)) == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;
    return DAK_PROCESSOR_OK;
}

static int processor_status_valid(DakProcessorStatus status) {
    return status >= DAK_PROCESSOR_OK &&
           status <= DAK_PROCESSOR_OUTPUT_TOO_LARGE;
}

static DakProcessorStatus qualify_power_adapter(
    const DakProcessorPlatformOps *ops,
    uint32_t cpu_id,
    uint32_t topology_generation
) {
    if (ops == NULL) return DAK_PROCESSOR_INVALID_ARGUMENT;
    if ((ops->capabilities & DAK_PROCESSOR_CAP_POWER_CONTROL) == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;
    if (ops->qualify_power_adapter == NULL)
        return DAK_PROCESSOR_UNSUPPORTED;

    const DakProcessorStatus status = ops->qualify_power_adapter(
        ops->context, cpu_id, topology_generation
    );
    if (!processor_status_valid(status)) return DAK_PROCESSOR_ADAPTER_FAILURE;
    return status;
}

DakProcessorStatus dak_processor_apply_frequency_cap(
    const DakProcessorPlatformOps *ops,
    uint32_t cpu_id, uint32_t minimum_khz, uint32_t target_khz,
    uint32_t maximum_khz, uint32_t topology_generation
) {
    if (ops == NULL || cpu_id >= DAK_PROCESSOR_MAX_LOGICAL_CPUS ||
        topology_generation == 0U || minimum_khz == 0U ||
        minimum_khz > target_khz || target_khz > maximum_khz)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if ((ops->capabilities & DAK_PROCESSOR_CAP_POWER_CONTROL) == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;
    if (ops->set_frequency_cap == NULL)
        return DAK_PROCESSOR_UNSUPPORTED;

    DakProcessorStatus status = qualify_power_adapter(
        ops, cpu_id, topology_generation
    );
    if (status != DAK_PROCESSOR_OK) return status;

    status = ops->set_frequency_cap(
        ops->context, cpu_id, minimum_khz, target_khz, maximum_khz,
        topology_generation
    );
    return processor_status_valid(status)
        ? status
        : DAK_PROCESSOR_ADAPTER_FAILURE;
}

DakProcessorStatus dak_processor_apply_power_profile(
    const DakProcessorPlatformOps *ops, uint32_t cpu_id,
    DakProcessorPowerProfile profile, uint32_t topology_generation
) {
    if (cpu_id >= DAK_PROCESSOR_MAX_LOGICAL_CPUS ||
        topology_generation == 0U ||
        (unsigned)profile > (unsigned)DAK_PROCESSOR_POWER_THERMAL_GUARD)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (ops == NULL ||
        (ops->capabilities & DAK_PROCESSOR_CAP_POWER_CONTROL) == 0U)
        return DAK_PROCESSOR_ACCESS_DENIED;
    if (ops->set_power_profile == NULL)
        return DAK_PROCESSOR_UNSUPPORTED;

    DakProcessorStatus status = qualify_power_adapter(
        ops, cpu_id, topology_generation
    );
    if (status != DAK_PROCESSOR_OK) return status;

    status = ops->set_power_profile(
        ops->context, cpu_id, profile, topology_generation
    );
    return processor_status_valid(status)
        ? status
        : DAK_PROCESSOR_ADAPTER_FAILURE;
}

DakProcessorStatus dak_processor_debug_capture(
    const DakProcessorPlatformOps *ops,
    const DakProcessorDebugSession *session,
    uint32_t logical_cpu_count, uint8_t *buffer,
    size_t buffer_capacity, size_t *bytes_written
) {
    if (bytes_written == NULL || buffer == NULL || buffer_capacity == 0U)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    *bytes_written = 0U;
    DakProcessorStatus status =
        dak_processor_debug_session_validate(session, logical_cpu_count);
    if (status != DAK_PROCESSOR_OK) return status;
    if (buffer_capacity > DAK_PROCESSOR_MAX_DEBUG_BYTES ||
        session->capture_limit > buffer_capacity)
        return DAK_PROCESSOR_OUTPUT_TOO_LARGE;
    if (ops == NULL ||
        (ops->capabilities & DAK_PROCESSOR_CAP_DEBUG_CAPTURE) == 0U ||
        ops->debug_capture == NULL)
        return DAK_PROCESSOR_ACCESS_DENIED;

    uint32_t flags = 0U;
    if (session->trace_enabled != 0U) flags |= UINT32_C(1);
    if (session->single_step_enabled != 0U) flags |= UINT32_C(2);
    size_t produced = 0U;
    status = ops->debug_capture(
        ops->context, session->cpu_id, flags, session->timeout_ms,
        buffer, session->capture_limit, &produced
    );
    if (status != DAK_PROCESSOR_OK) return status;
    if (produced > session->capture_limit || produced > buffer_capacity)
        return DAK_PROCESSOR_ADAPTER_FAILURE;
    *bytes_written = produced;
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_stage_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorRevision *active,
    const DakProcessorRevision *candidate,
    const DakProcessorEvidence *evidence,
    const uint8_t *image, size_t image_size,
    const uint8_t *signature, size_t signature_size,
    int abi_compatible, int safe_point, int quiescent,
    int rollback_ready, DakProcessorPatchTicket *ticket
) {
    if (ticket == NULL || image == NULL || image_size == 0U ||
        image_size > DAK_PROCESSOR_MAX_PATCH_BYTES ||
        signature == NULL || signature_size == 0U ||
        signature_size > 4096U || candidate == NULL)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    ticket->token = 0U;
    ticket->generation = 0U;
    ticket->abi_major = 0U;
    zero_bytes(ticket->digest, sizeof(ticket->digest));

    DakProcessorStatus status = dak_processor_live_update_validate(
        active, candidate, evidence, 1, abi_compatible,
        safe_point, quiescent, rollback_ready
    );
    if (status != DAK_PROCESSOR_OK) return status;

    if (ops == NULL ||
        (ops->capabilities & DAK_PROCESSOR_CAP_PATCH_STAGE) == 0U ||
        ops->verify_artifact == NULL || ops->stage_patch == NULL)
        return DAK_PROCESSOR_ACCESS_DENIED;

    status = ops->verify_artifact(
        ops->context, image, image_size, candidate->source_digest,
        signature, signature_size
    );
    if (status != DAK_PROCESSOR_OK) return status;

    uint64_t adapter_ticket = 0U;
    status = ops->stage_patch(
        ops->context, candidate->generation, candidate->source_digest,
        image, image_size, &adapter_ticket
    );
    if (status != DAK_PROCESSOR_OK) return status;
    if (adapter_ticket == 0U) return DAK_PROCESSOR_ADAPTER_FAILURE;

    ticket->token = adapter_ticket;
    ticket->generation = candidate->generation;
    ticket->abi_major = candidate->abi_major;
    copy_bytes(ticket->digest, candidate->source_digest, sizeof(ticket->digest));
    return DAK_PROCESSOR_OK;
}

DakProcessorStatus dak_processor_activate_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorPatchTicket *ticket,
    int safe_point, int quiescent
) {
    if (ticket == NULL || ticket->token == 0U || ticket->generation == 0U)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (!safe_point || !quiescent) return DAK_PROCESSOR_NOT_QUIESCENT;
    if (ops == NULL ||
        (ops->capabilities & DAK_PROCESSOR_CAP_PATCH_ACTIVATE) == 0U ||
        ops->activate_patch == NULL)
        return DAK_PROCESSOR_ACCESS_DENIED;
    return ops->activate_patch(ops->context, ticket->token,
                               ticket->generation);
}

DakProcessorStatus dak_processor_rollback_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorPatchTicket *ticket,
    uint64_t known_good_generation
) {
    if (ticket == NULL || ticket->token == 0U ||
        ticket->generation == 0U || known_good_generation == 0U ||
        known_good_generation >= ticket->generation)
        return DAK_PROCESSOR_INVALID_ARGUMENT;
    if (ops == NULL ||
        (ops->capabilities & DAK_PROCESSOR_CAP_PATCH_ROLLBACK) == 0U ||
        ops->rollback_patch == NULL)
        return DAK_PROCESSOR_ACCESS_DENIED;
    return ops->rollback_patch(ops->context, ticket->token,
                               known_good_generation);
}

const char *dak_processor_status_name(DakProcessorStatus status) {
    switch (status) {
    case DAK_PROCESSOR_OK: return "ok";
    case DAK_PROCESSOR_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_PROCESSOR_INVALID_TOPOLOGY: return "invalid-topology";
    case DAK_PROCESSOR_DUPLICATE_CPU: return "duplicate-cpu";
    case DAK_PROCESSOR_STALE_GENERATION: return "stale-generation";
    case DAK_PROCESSOR_INVALID_STATE: return "invalid-state";
    case DAK_PROCESSOR_NOT_QUIESCENT: return "not-quiescent";
    case DAK_PROCESSOR_ACCESS_DENIED: return "access-denied";
    case DAK_PROCESSOR_INCOMPATIBLE_ABI: return "incompatible-abi";
    case DAK_PROCESSOR_INVALID_EVIDENCE: return "invalid-evidence";
    case DAK_PROCESSOR_UNSUPPORTED: return "unsupported";
    case DAK_PROCESSOR_ADAPTER_FAILURE: return "adapter-failure";
    case DAK_PROCESSOR_OUTPUT_TOO_LARGE: return "output-too-large";
    }
    return "unknown";
}
