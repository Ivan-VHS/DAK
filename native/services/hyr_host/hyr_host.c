#include "dak/hyr/host.h"

#include <string.h>

#define DAK_HYR_SESSION_ACTIVE 1u

static void fault_session(DakHyrHostSession *session)
{
    if (session != NULL) {
        session->faulted = 1u;
    }
}

static int host_ops_valid(const DakHyrHostOps *ops)
{
    return ops != NULL &&
        ops->abi_version == DAK_HYR_HOST_ABI_VERSION &&
        ops->struct_size == (uint32_t)sizeof(*ops) &&
        ops->authorize != NULL &&
        ops->read_input_batch != NULL &&
        ops->submit_input_batch != NULL &&
        ops->advance != NULL &&
        ops->acquire_surface != NULL &&
        ops->render != NULL &&
        ops->present != NULL &&
        ops->release_surface != NULL;
}

static int surface_valid(const DakHyrSurface *surface)
{
    size_t required_pixels;

    if (surface == NULL || surface->pixels == NULL ||
        surface->width == 0u || surface->height == 0u ||
        surface->width > DAK_HYR_HOST_MAX_DIMENSION ||
        surface->height > DAK_HYR_HOST_MAX_DIMENSION ||
        surface->pitch_pixels < surface->width ||
        surface->pixel_format != DAK_HYR_HOST_PIXEL_ARGB8888) {
        return 0;
    }

    if ((size_t)surface->pitch_pixels > SIZE_MAX / (size_t)surface->height) {
        return 0;
    }

    required_pixels = (size_t)surface->pitch_pixels * (size_t)surface->height;
    return required_pixels <= surface->buffer_bytes / sizeof(uint32_t);
}

static DakHyrHostStatus authorize(
    DakHyrHostSession *session,
    uint64_t required_rights)
{
    const int result = session->ops.authorize(
        session->ops.context,
        session->session_id,
        session->session_generation,
        session->authority_epoch,
        required_rights
    );

    if (result == 0) {
        return DAK_HYR_HOST_OK;
    }

    if (result > 0) {
        return DAK_HYR_HOST_ACCESS_DENIED;
    }

    fault_session(session);
    return DAK_HYR_HOST_PROVIDER_FAILURE;
}

static DakHyrHostStatus validate_input_batch(
    const DakHyrHostSession *session,
    const DakHyrInputEvent *events,
    uint32_t count,
    uint32_t max_steps,
    uint64_t *out_last_sequence)
{
    uint64_t expected_sequence;
    uint64_t previous_target_tick;
    uint64_t max_tick;
    uint32_t index;

    if (session == NULL || out_last_sequence == NULL ||
        count > DAK_HYR_HOST_MAX_INPUTS || (count > 0u && events == NULL)) {
        return DAK_HYR_HOST_INVALID_ARGUMENT;
    }

    if (session->current_tick > UINT64_MAX - (uint64_t)max_steps) {
        return DAK_HYR_HOST_OVERFLOW;
    }

    max_tick = session->current_tick + (uint64_t)max_steps;
    if (session->last_input_sequence == UINT64_MAX && count > 0u) {
        return DAK_HYR_HOST_OVERFLOW;
    }
    expected_sequence = session->last_input_sequence + 1u;
    previous_target_tick = session->current_tick;

    for (index = 0u; index < count; ++index) {
        const DakHyrInputEvent *event = &events[index];

        if (event->sequence != expected_sequence) {
            return DAK_HYR_HOST_INPUT_SEQUENCE_MISMATCH;
        }
        if (expected_sequence == UINT64_MAX && index + 1u < count) {
            return DAK_HYR_HOST_OVERFLOW;
        }
        if (event->device_generation == 0u ||
            event->kind < (uint32_t)DAK_HYR_INPUT_KEY ||
            event->kind > (uint32_t)DAK_HYR_INPUT_SYSTEM_NAV ||
            event->reserved != 0u ||
            event->target_tick < previous_target_tick ||
            event->target_tick > max_tick) {
            return DAK_HYR_HOST_INVALID_INPUT;
        }
        previous_target_tick = event->target_tick;
        ++expected_sequence;
    }

    *out_last_sequence = count == 0u
        ? session->last_input_sequence
        : events[count - 1u].sequence;
    return DAK_HYR_HOST_OK;
}

DakHyrHostStatus dak_hyr_host_session_init(
    DakHyrHostSession *session,
    const DakHyrHostOps *ops,
    uint64_t session_id,
    uint64_t session_generation,
    uint64_t authority_epoch,
    uint64_t start_clock_ns,
    uint64_t initial_tick)
{
    if (session == NULL || ops == NULL ||
        session_id == 0u || session_generation == 0u || authority_epoch == 0u) {
        return DAK_HYR_HOST_INVALID_ARGUMENT;
    }
    if (ops->abi_version != DAK_HYR_HOST_ABI_VERSION ||
        ops->struct_size != (uint32_t)sizeof(*ops)) {
        return DAK_HYR_HOST_ABI_MISMATCH;
    }
    if (!host_ops_valid(ops)) {
        return DAK_HYR_HOST_INVALID_ARGUMENT;
    }

    memset(session, 0, sizeof(*session));
    session->ops = *ops;
    session->session_id = session_id;
    session->session_generation = session_generation;
    session->authority_epoch = authority_epoch;
    session->last_clock_ns = start_clock_ns;
    session->current_tick = initial_tick;
    session->active = DAK_HYR_SESSION_ACTIVE;
    return DAK_HYR_HOST_OK;
}

DakHyrHostStatus dak_hyr_host_frame(
    DakHyrHostSession *session,
    uint64_t monotonic_now_ns,
    uint32_t max_steps,
    DakHyrFrameReport *out_report)
{
    DakHyrInputEvent events[DAK_HYR_HOST_MAX_INPUTS];
    DakHyrStepReport step_report;
    DakHyrSurface surface;
    DakHyrHostStatus status;
    uint64_t elapsed_ns;
    uint64_t accepted_last_sequence;
    uint32_t input_count = 0u;
    int surface_acquired = 0;

    if (session == NULL || out_report == NULL ||
        max_steps == 0u || max_steps > DAK_HYR_HOST_MAX_STEPS) {
        return DAK_HYR_HOST_INVALID_ARGUMENT;
    }
    if (session->active != DAK_HYR_SESSION_ACTIVE || session->faulted != 0u) {
        return DAK_HYR_HOST_STALE_SESSION;
    }
    if (session->frame_count == UINT64_MAX) {
        fault_session(session);
        return DAK_HYR_HOST_OVERFLOW;
    }
    if (monotonic_now_ns < session->last_clock_ns) {
        fault_session(session);
        return DAK_HYR_HOST_CLOCK_REGRESSION;
    }

    elapsed_ns = monotonic_now_ns - session->last_clock_ns;
    if (elapsed_ns > DAK_HYR_HOST_MAX_FRAME_DELTA_NS) {
        fault_session(session);
        return DAK_HYR_HOST_FRAME_DELTA_EXCEEDED;
    }

    status = authorize(
        session,
        DAK_HYR_RIGHT_INPUT | DAK_HYR_RIGHT_SIMULATE
    );
    if (status != DAK_HYR_HOST_OK) {
        return status;
    }

    memset(events, 0, sizeof(events));
    if (session->ops.read_input_batch(
            session->ops.context,
            session->last_input_sequence,
            session->current_tick,
            max_steps,
            events,
            DAK_HYR_HOST_MAX_INPUTS,
            &input_count) != 0) {
        fault_session(session);
        return DAK_HYR_HOST_PROVIDER_FAILURE;
    }
    if (input_count > DAK_HYR_HOST_MAX_INPUTS) {
        fault_session(session);
        return DAK_HYR_HOST_CAPACITY_EXCEEDED;
    }

    status = validate_input_batch(
        session,
        events,
        input_count,
        max_steps,
        &accepted_last_sequence
    );
    if (status != DAK_HYR_HOST_OK) {
        fault_session(session);
        return status;
    }

    if (input_count > 0u) {
        if (session->ops.submit_input_batch(
                session->ops.context,
                events,
                input_count) != 0) {
            fault_session(session);
            return DAK_HYR_HOST_PROVIDER_FAILURE;
        }
        session->last_input_sequence = accepted_last_sequence;
    }

    memset(&step_report, 0, sizeof(step_report));
    if (session->ops.advance(
            session->ops.context,
            elapsed_ns,
            max_steps,
            &step_report) != 0) {
        fault_session(session);
        return DAK_HYR_HOST_ENGINE_FAILURE;
    }
    if (step_report.steps > max_steps ||
        session->current_tick > UINT64_MAX - (uint64_t)step_report.steps ||
        step_report.tick != session->current_tick + (uint64_t)step_report.steps ||
        step_report.backlog > (uint64_t)DAK_HYR_HOST_MAX_STEPS) {
        fault_session(session);
        return DAK_HYR_HOST_ENGINE_FAILURE;
    }

    session->current_tick = step_report.tick;
    session->last_clock_ns = monotonic_now_ns;

    status = authorize(
        session,
        DAK_HYR_RIGHT_RENDER | DAK_HYR_RIGHT_PRESENT
    );
    if (status != DAK_HYR_HOST_OK) {
        fault_session(session);
        return status;
    }

    memset(&surface, 0, sizeof(surface));
    if (session->ops.acquire_surface(session->ops.context, &surface) != 0) {
        fault_session(session);
        return DAK_HYR_HOST_PROVIDER_FAILURE;
    }
    surface_acquired = 1;

    if (!surface_valid(&surface)) {
        status = DAK_HYR_HOST_INVALID_SURFACE;
    } else if (session->ops.render(session->ops.context, &surface) != 0) {
        status = DAK_HYR_HOST_ENGINE_FAILURE;
    } else if (session->ops.present(session->ops.context, &surface) != 0) {
        status = DAK_HYR_HOST_PROVIDER_FAILURE;
    } else {
        status = DAK_HYR_HOST_OK;
    }

    if (surface_acquired != 0) {
        session->ops.release_surface(session->ops.context, &surface);
    }
    if (status != DAK_HYR_HOST_OK) {
        fault_session(session);
        return status;
    }

    ++session->frame_count;
    *out_report = (DakHyrFrameReport){
        session->frame_count,
        session->current_tick,
        session->last_input_sequence,
        step_report.steps,
        input_count,
        step_report.backlog
    };
    return DAK_HYR_HOST_OK;
}

DakHyrHostStatus dak_hyr_host_session_stop(DakHyrHostSession *session)
{
    if (session == NULL) {
        return DAK_HYR_HOST_INVALID_ARGUMENT;
    }
    session->active = 0u;
    return DAK_HYR_HOST_OK;
}
