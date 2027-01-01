#include "potreby/dak_session.h"

#include <string.h>

static int multiply_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || (right != 0u && left > UINT64_MAX / right)) return 0;
    *out = left * right;
    return 1;
}

static int lease_state_valid(uint32_t state)
{
    return state >= (uint32_t)POTREBY_DAK_SESSION_ACTIVE &&
        state <= (uint32_t)POTREBY_DAK_SESSION_REVOKED;
}

static PotrebyDakSessionStatus validate_lease(const PotrebyDakSessionLease *lease)
{
    uint64_t minimum_pitch;
    uint64_t minimum_buffer;
    if (lease == NULL) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    if (lease->struct_size != (uint32_t)sizeof(*lease) ||
        lease->abi_major != POTREBY_DAK_SESSION_ABI_MAJOR ||
        lease->abi_minor > POTREBY_DAK_SESSION_ABI_MINOR) {
        return POTREBY_DAK_SESSION_ABI_MISMATCH;
    }
    if (!lease_state_valid(lease->state) || lease->session_id == 0u ||
        lease->session_generation == 0u || lease->authority_epoch == 0u ||
        lease->tick_rate_hz != 60u || lease->reserved != 0u) {
        return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    }
    if ((lease->capabilities & ~POTREBY_DAK_CAP_KNOWN_MASK) != 0u ||
        (lease->state != (uint32_t)POTREBY_DAK_SESSION_REVOKED &&
         (lease->capabilities & POTREBY_DAK_CAP_CLOCK_READ) == 0u)) {
        return POTREBY_DAK_SESSION_ACCESS_DENIED;
    }
    if (lease->state == (uint32_t)POTREBY_DAK_SESSION_ACTIVE &&
        (lease->capabilities & POTREBY_DAK_CAP_ACTIVE_REQUIRED) !=
            POTREBY_DAK_CAP_ACTIVE_REQUIRED) {
        return POTREBY_DAK_SESSION_ACCESS_DENIED;
    }
    if (lease->surface_id == 0u || lease->surface_generation == 0u ||
        lease->surface_width == 0u || lease->surface_height == 0u ||
        lease->surface_width > POTREBY_DAK_SESSION_MAX_WIDTH ||
        lease->surface_height > POTREBY_DAK_SESSION_MAX_HEIGHT ||
        lease->pixel_format != POTREBY_DAK_SESSION_ARGB8888) {
        return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    }
    if (!multiply_u64((uint64_t)lease->surface_width, UINT64_C(4), &minimum_pitch) ||
        (uint64_t)lease->surface_pitch_bytes < minimum_pitch ||
        !multiply_u64((uint64_t)lease->surface_pitch_bytes,
                      (uint64_t)lease->surface_height, &minimum_buffer) ||
        lease->surface_buffer_bytes < minimum_buffer) {
        return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    }
    if (lease->max_surface_bytes < lease->surface_buffer_bytes ||
        lease->max_surface_bytes > POTREBY_DAK_SESSION_MAX_SURFACE_BYTES ||
        lease->max_memory_bytes == 0u ||
        lease->max_memory_bytes > POTREBY_DAK_SESSION_MAX_MEMORY_BYTES ||
        lease->max_input_events_per_tick == 0u ||
        lease->max_input_events_per_tick > POTREBY_DAK_SESSION_MAX_INPUT_EVENTS ||
        lease->max_render_commands == 0u ||
        lease->max_render_commands > POTREBY_DAK_SESSION_MAX_RENDER_COMMANDS ||
        lease->max_frame_time_us == 0u || lease->max_frame_time_us > 33333u ||
        lease->max_cpu_time_us_per_tick == 0u ||
        lease->max_cpu_time_us_per_tick > 16666u ||
        lease->max_workers == 0u || lease->max_workers > POTREBY_DAK_SESSION_MAX_WORKERS) {
        return POTREBY_DAK_SESSION_QUOTA_EXCEEDED;
    }
    return POTREBY_DAK_SESSION_OK;
}

static PotrebyDakSessionStatus validate_guard(const PotrebyDakSessionGuard *guard)
{
    if (guard == NULL || guard->initialized != 1u || guard->reserved != 0u)
        return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    return validate_lease(&guard->lease);
}

static int same_authority(
    const PotrebyDakSessionLease *lease,
    uint64_t session_id,
    uint64_t generation,
    uint64_t epoch
)
{
    return lease->session_id == session_id &&
        lease->session_generation == generation &&
        lease->authority_epoch == epoch;
}


static int session_transition_allowed(uint32_t old_state, uint32_t new_state)
{
    if (old_state == new_state) return 1;
    switch (old_state) {
        case POTREBY_DAK_SESSION_ACTIVE:
        case POTREBY_DAK_SESSION_BACKGROUND:
        case POTREBY_DAK_SESSION_SUSPENDED:
            return new_state == POTREBY_DAK_SESSION_ACTIVE ||
                new_state == POTREBY_DAK_SESSION_BACKGROUND ||
                new_state == POTREBY_DAK_SESSION_SUSPENDED ||
                new_state == POTREBY_DAK_SESSION_STOPPING ||
                new_state == POTREBY_DAK_SESSION_REVOKED;
        case POTREBY_DAK_SESSION_STOPPING:
            return new_state == POTREBY_DAK_SESSION_REVOKED;
        case POTREBY_DAK_SESSION_REVOKED:
        default:
            return 0;
    }
}

static int surface_descriptor_changed(
    const PotrebyDakSessionLease *old_lease,
    const PotrebyDakSessionLease *new_lease
)
{
    return old_lease->surface_id != new_lease->surface_id ||
        old_lease->surface_width != new_lease->surface_width ||
        old_lease->surface_height != new_lease->surface_height ||
        old_lease->surface_pitch_bytes != new_lease->surface_pitch_bytes ||
        old_lease->pixel_format != new_lease->pixel_format ||
        old_lease->surface_buffer_bytes != new_lease->surface_buffer_bytes;
}

PotrebyDakSessionStatus potreby_dak_session_guard_init(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakSessionLease *lease
)
{
    PotrebyDakSessionStatus status;
    if (guard == NULL || lease == NULL) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    status = validate_lease(lease);
    if (status != POTREBY_DAK_SESSION_OK) return status;
    memset(guard, 0, sizeof(*guard));
    guard->lease = *lease;
    guard->last_input_sequence = lease->input_sequence_floor;
    guard->last_tick_id = lease->tick_id_floor;
    guard->initialized = 1u;
    return POTREBY_DAK_SESSION_OK;
}

PotrebyDakSessionStatus potreby_dak_session_guard_refresh(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakSessionLease *lease
)
{
    PotrebyDakSessionStatus status = validate_guard(guard);
    uint64_t previous_epoch;
    if (status != POTREBY_DAK_SESSION_OK) return status;
    status = validate_lease(lease);
    if (status != POTREBY_DAK_SESSION_OK) return status;
    previous_epoch = guard->lease.authority_epoch;
    if (lease->session_id != guard->lease.session_id ||
        lease->session_generation != guard->lease.session_generation ||
        lease->authority_epoch < previous_epoch ||
        lease->surface_generation < guard->lease.surface_generation ||
        lease->input_sequence_floor < guard->last_input_sequence ||
        lease->tick_id_floor < guard->last_tick_id ||
        !session_transition_allowed(guard->lease.state, lease->state) ||
        (lease->authority_epoch == previous_epoch &&
         lease->capabilities != guard->lease.capabilities) ||
        (surface_descriptor_changed(&guard->lease, lease) &&
         lease->surface_generation <= guard->lease.surface_generation)) {
        return POTREBY_DAK_SESSION_STALE_LEASE;
    }
    guard->lease = *lease;
    if (lease->authority_epoch > previous_epoch) {
        guard->last_input_sequence = lease->input_sequence_floor;
        guard->last_tick_id = lease->tick_id_floor;
    } else {
        if (lease->input_sequence_floor > guard->last_input_sequence)
            guard->last_input_sequence = lease->input_sequence_floor;
        if (lease->tick_id_floor > guard->last_tick_id)
            guard->last_tick_id = lease->tick_id_floor;
    }
    return POTREBY_DAK_SESSION_OK;
}

PotrebyDakSessionStatus potreby_dak_session_admit_input(
    PotrebyDakSessionGuard *guard,
    const PotrebyDakInputBatch *batch
)
{
    PotrebyDakSessionStatus status = validate_guard(guard);
    if (status != POTREBY_DAK_SESSION_OK) return status;
    if (batch == NULL || batch->reserved != 0u) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    if (!same_authority(&guard->lease, batch->session_id,
                        batch->session_generation, batch->authority_epoch)) {
        return POTREBY_DAK_SESSION_STALE_LEASE;
    }
    if (guard->lease.state != (uint32_t)POTREBY_DAK_SESSION_ACTIVE)
        return POTREBY_DAK_SESSION_BAD_STATE;
    if ((guard->lease.capabilities & POTREBY_DAK_CAP_INPUT_READ) == 0u)
        return POTREBY_DAK_SESSION_ACCESS_DENIED;
    if (batch->sequence == 0u || batch->sequence <= guard->last_input_sequence ||
        batch->tick_id < guard->last_tick_id) {
        return POTREBY_DAK_SESSION_STALE_LEASE;
    }
    if (batch->event_count == 0u) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    if (batch->event_count > guard->lease.max_input_events_per_tick ||
        batch->event_count > POTREBY_DAK_SESSION_MAX_INPUT_EVENTS) {
        return POTREBY_DAK_SESSION_QUOTA_EXCEEDED;
    }
    guard->last_input_sequence = batch->sequence;
    guard->last_tick_id = batch->tick_id;
    return POTREBY_DAK_SESSION_OK;
}

PotrebyDakSessionStatus potreby_dak_session_admit_present(
    const PotrebyDakSessionGuard *guard,
    const PotrebyDakPresentRequest *request
)
{
    uint64_t minimum_pitch;
    uint64_t minimum_buffer;
    PotrebyDakSessionStatus status = validate_guard(guard);
    if (status != POTREBY_DAK_SESSION_OK) return status;
    if (request == NULL) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    if (!same_authority(&guard->lease, request->session_id,
                        request->session_generation, request->authority_epoch) ||
        request->surface_id != guard->lease.surface_id ||
        request->surface_generation != guard->lease.surface_generation) {
        return POTREBY_DAK_SESSION_STALE_LEASE;
    }
    if (guard->lease.state != (uint32_t)POTREBY_DAK_SESSION_ACTIVE)
        return POTREBY_DAK_SESSION_BAD_STATE;
    if ((guard->lease.capabilities & POTREBY_DAK_CAP_SURFACE_PRESENT) == 0u)
        return POTREBY_DAK_SESSION_ACCESS_DENIED;
    if (request->width != guard->lease.surface_width ||
        request->height != guard->lease.surface_height ||
        request->pixel_format != guard->lease.pixel_format ||
        request->width == 0u || request->height == 0u ||
        request->width > POTREBY_DAK_SESSION_MAX_WIDTH ||
        request->height > POTREBY_DAK_SESSION_MAX_HEIGHT ||
        !multiply_u64((uint64_t)request->width, UINT64_C(4), &minimum_pitch) ||
        (uint64_t)request->pitch_bytes < minimum_pitch ||
        !multiply_u64((uint64_t)request->pitch_bytes,
                      (uint64_t)request->height, &minimum_buffer) ||
        request->buffer_bytes < minimum_buffer ||
        request->buffer_bytes > guard->lease.max_surface_bytes ||
        request->buffer_bytes < guard->lease.surface_buffer_bytes) {
        return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    }
    if (request->render_command_count > guard->lease.max_render_commands ||
        request->render_command_count > POTREBY_DAK_SESSION_MAX_RENDER_COMMANDS ||
        request->frame_time_us > guard->lease.max_frame_time_us) {
        return POTREBY_DAK_SESSION_QUOTA_EXCEEDED;
    }
    return POTREBY_DAK_SESSION_OK;
}

PotrebyDakSessionStatus potreby_dak_session_check_usage(
    const PotrebyDakSessionGuard *guard,
    const PotrebyDakUsageSample *sample,
    uint32_t *out_exceeded_mask
)
{
    uint32_t exceeded = 0u;
    PotrebyDakSessionStatus status = validate_guard(guard);
    if (out_exceeded_mask != NULL) *out_exceeded_mask = 0u;
    if (status != POTREBY_DAK_SESSION_OK) return status;
    if (sample == NULL || out_exceeded_mask == NULL) return POTREBY_DAK_SESSION_INVALID_ARGUMENT;
    if (!same_authority(&guard->lease, sample->session_id,
                        sample->session_generation, sample->authority_epoch) ||
        sample->tick_id < guard->last_tick_id) {
        return POTREBY_DAK_SESSION_STALE_LEASE;
    }
    if (sample->resident_memory_bytes > guard->lease.max_memory_bytes)
        exceeded |= POTREBY_DAK_USAGE_MEMORY;
    if (sample->surface_bytes > guard->lease.max_surface_bytes)
        exceeded |= POTREBY_DAK_USAGE_SURFACE;
    if (sample->cpu_time_us > guard->lease.max_cpu_time_us_per_tick)
        exceeded |= POTREBY_DAK_USAGE_CPU;
    if (sample->worker_count > guard->lease.max_workers)
        exceeded |= POTREBY_DAK_USAGE_WORKERS;
    *out_exceeded_mask = exceeded;
    return exceeded == 0u ? POTREBY_DAK_SESSION_OK : POTREBY_DAK_SESSION_QUOTA_EXCEEDED;
}

const char *potreby_dak_session_status_name(PotrebyDakSessionStatus status)
{
    switch (status) {
        case POTREBY_DAK_SESSION_OK: return "ok";
        case POTREBY_DAK_SESSION_INVALID_ARGUMENT: return "invalid-argument";
        case POTREBY_DAK_SESSION_ABI_MISMATCH: return "abi-mismatch";
        case POTREBY_DAK_SESSION_STALE_LEASE: return "stale-lease";
        case POTREBY_DAK_SESSION_ACCESS_DENIED: return "access-denied";
        case POTREBY_DAK_SESSION_BAD_STATE: return "bad-state";
        case POTREBY_DAK_SESSION_QUOTA_EXCEEDED: return "quota-exceeded";
        case POTREBY_DAK_SESSION_UNSUPPORTED: return "unsupported";
        default: return "unknown";
    }
}
