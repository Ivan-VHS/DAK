#include "dak/hyr/host.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TEST_NS_PER_SECOND UINT64_C(1000000000)

typedef struct FakeHost {
    int allowed;
    int read_result;
    int submit_result;
    int advance_result;
    int acquire_result;
    int render_result;
    int present_result;
    int invalid_surface;
    uint32_t read_calls;
    uint32_t submit_calls;
    uint32_t advance_calls;
    uint32_t acquire_calls;
    uint32_t render_calls;
    uint32_t present_calls;
    uint32_t release_calls;
    uint64_t accumulator;
    uint64_t tick;
    uint64_t submitted_sequence;
    DakHyrInputEvent events[4];
    uint32_t event_count;
    uint32_t pixels[8u * 8u];
} FakeHost;

static int fake_authorize(
    void *context,
    uint64_t session_id,
    uint64_t generation,
    uint64_t epoch,
    uint64_t rights)
{
    FakeHost *host = (FakeHost *)context;
    assert(session_id == 77u);
    assert(generation == 2u);
    assert(epoch == 3u);
    assert((rights & ~DAK_HYR_RIGHTS_ALL) == 0u);
    return host->allowed ? 0 : 1;
}

static int fake_read_inputs(
    void *context,
    uint64_t after_sequence,
    uint64_t first_tick,
    uint32_t lookahead,
    DakHyrInputEvent *events,
    uint32_t capacity,
    uint32_t *out_count)
{
    FakeHost *host = (FakeHost *)context;
    uint32_t count = 0u;
    uint32_t index;
    (void)first_tick;
    (void)lookahead;

    ++host->read_calls;
    if (host->read_result != 0) return host->read_result;
    for (index = 0u; index < host->event_count; ++index) {
        if (host->events[index].sequence > after_sequence) {
            if (count >= capacity) return -1;
            events[count] = host->events[index];
            ++count;
        }
    }
    *out_count = count;
    return 0;
}

static int fake_submit_inputs(
    void *context,
    const DakHyrInputEvent *events,
    uint32_t count)
{
    FakeHost *host = (FakeHost *)context;
    ++host->submit_calls;
    if (host->submit_result != 0) return host->submit_result;
    if (count > 0u) {
        host->submitted_sequence = events[count - 1u].sequence;
    }
    return 0;
}

static int fake_advance(
    void *context,
    uint64_t elapsed_ns,
    uint32_t max_steps,
    DakHyrStepReport *out_report)
{
    FakeHost *host = (FakeHost *)context;
    uint64_t scaled;
    uint64_t available_steps;
    uint32_t steps;

    ++host->advance_calls;
    if (host->advance_result != 0) return host->advance_result;

    scaled = elapsed_ns * UINT64_C(60) + host->accumulator;
    available_steps = scaled / TEST_NS_PER_SECOND;
    steps = available_steps > (uint64_t)max_steps
        ? max_steps
        : (uint32_t)available_steps;
    host->accumulator = scaled - (uint64_t)steps * TEST_NS_PER_SECOND;
    host->tick += (uint64_t)steps;

    out_report->steps = steps;
    out_report->tick = host->tick;
    out_report->backlog = host->accumulator / TEST_NS_PER_SECOND;
    return 0;
}

static int fake_acquire_surface(void *context, DakHyrSurface *out_surface)
{
    FakeHost *host = (FakeHost *)context;
    ++host->acquire_calls;
    if (host->acquire_result != 0) return host->acquire_result;

    *out_surface = (DakHyrSurface){
        host->pixels,
        sizeof(host->pixels),
        8u,
        8u,
        host->invalid_surface ? 7u : 8u,
        DAK_HYR_HOST_PIXEL_ARGB8888
    };
    return 0;
}

static int fake_render(void *context, const DakHyrSurface *surface)
{
    FakeHost *host = (FakeHost *)context;
    assert(surface != NULL);
    ++host->render_calls;
    return host->render_result;
}

static int fake_present(void *context, const DakHyrSurface *surface)
{
    FakeHost *host = (FakeHost *)context;
    assert(surface != NULL);
    ++host->present_calls;
    return host->present_result;
}

static void fake_release_surface(void *context, const DakHyrSurface *surface)
{
    FakeHost *host = (FakeHost *)context;
    assert(surface != NULL);
    ++host->release_calls;
}

static DakHyrHostOps make_ops(FakeHost *host)
{
    DakHyrHostOps ops;
    memset(&ops, 0, sizeof(ops));
    ops.abi_version = DAK_HYR_HOST_ABI_VERSION;
    ops.struct_size = (uint32_t)sizeof(ops);
    ops.context = host;
    ops.authorize = fake_authorize;
    ops.read_input_batch = fake_read_inputs;
    ops.submit_input_batch = fake_submit_inputs;
    ops.advance = fake_advance;
    ops.acquire_surface = fake_acquire_surface;
    ops.render = fake_render;
    ops.present = fake_present;
    ops.release_surface = fake_release_surface;
    return ops;
}

static DakHyrHostStatus start_session(
    DakHyrHostSession *session,
    FakeHost *host)
{
    DakHyrHostOps ops = make_ops(host);
    return dak_hyr_host_session_init(
        session, &ops, 77u, 2u, 3u, TEST_NS_PER_SECOND, 0u
    );
}

static void test_successful_frame_and_input_order(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    host.event_count = 1u;
    host.events[0] = (DakHyrInputEvent){
        1u, 1u, 4u, 1u, DAK_HYR_INPUT_BUTTON, 7u, 1, 0u
    };
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session, TEST_NS_PER_SECOND + UINT64_C(16666667), 4u, &report
    ) == DAK_HYR_HOST_OK);

    assert(report.frame_index == 1u);
    assert(report.tick == 1u);
    assert(report.simulation_steps == 1u);
    assert(report.input_events == 1u);
    assert(report.last_input_sequence == 1u);
    assert(host.read_calls == 1u);
    assert(host.submit_calls == 1u);
    assert(host.submitted_sequence == 1u);
    assert(host.advance_calls == 1u);
    assert(host.render_calls == 1u);
    assert(host.present_calls == 1u);
    assert(host.release_calls == 1u);
}

static void test_denied_capability_has_no_side_effects(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;
    const uint64_t next_time = TEST_NS_PER_SECOND + UINT64_C(16666667);

    memset(&host, 0, sizeof(host));
    host.allowed = 0;
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(&session, next_time, 4u, &report)
           == DAK_HYR_HOST_ACCESS_DENIED);
    assert(host.read_calls == 0u);
    assert(host.advance_calls == 0u);
    assert(host.present_calls == 0u);

    host.allowed = 1;
    assert(dak_hyr_host_frame(&session, next_time, 4u, &report)
           == DAK_HYR_HOST_OK);
}

static void test_sequence_gap_faults_session(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    host.event_count = 1u;
    host.events[0] = (DakHyrInputEvent){
        2u, 1u, 1u, 1u, DAK_HYR_INPUT_KEY, 30u, 1, 0u
    };
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session, TEST_NS_PER_SECOND + UINT64_C(16666667), 4u, &report
    ) == DAK_HYR_HOST_INPUT_SEQUENCE_MISMATCH);
    assert(session.faulted == 1u);
    assert(host.submit_calls == 0u);
    assert(host.advance_calls == 0u);
}


static void test_target_ticks_must_be_nondecreasing(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    host.event_count = 2u;
    host.events[0] = (DakHyrInputEvent){
        1u, 2u, 1u, 1u, DAK_HYR_INPUT_KEY, 30u, 1, 0u
    };
    host.events[1] = (DakHyrInputEvent){
        2u, 1u, 1u, 1u, DAK_HYR_INPUT_KEY, 31u, 1, 0u
    };
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session, TEST_NS_PER_SECOND + UINT64_C(16666667), 4u, &report
    ) == DAK_HYR_HOST_INVALID_INPUT);
    assert(session.faulted == 1u);
    assert(host.submit_calls == 0u);
    assert(host.advance_calls == 0u);
}

static void test_invalid_surface_is_released_and_faulted(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    host.invalid_surface = 1;
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session, TEST_NS_PER_SECOND + UINT64_C(16666667), 4u, &report
    ) == DAK_HYR_HOST_INVALID_SURFACE);
    assert(session.faulted == 1u);
    assert(session.current_tick == 1u);
    assert(host.render_calls == 0u);
    assert(host.present_calls == 0u);
    assert(host.release_calls == 1u);
}

static void test_clock_regression_and_long_pause_fault(void)
{
    FakeHost host;
    DakHyrHostSession session;
    DakHyrFrameReport report;

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(&session, TEST_NS_PER_SECOND - 1u, 4u, &report)
           == DAK_HYR_HOST_CLOCK_REGRESSION);
    assert(session.faulted == 1u);

    memset(&host, 0, sizeof(host));
    host.allowed = 1;
    assert(start_session(&session, &host) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session,
        TEST_NS_PER_SECOND + DAK_HYR_HOST_MAX_FRAME_DELTA_NS + 1u,
        4u,
        &report
    ) == DAK_HYR_HOST_FRAME_DELTA_EXCEEDED);
    assert(session.faulted == 1u);
    assert(host.read_calls == 0u);
}

int main(void)
{
    test_successful_frame_and_input_order();
    test_denied_capability_has_no_side_effects();
    test_sequence_gap_faults_session();
    test_target_ticks_must_be_nondecreasing();
    test_invalid_surface_is_released_and_faulted();
    test_clock_regression_and_long_pause_fault();
    puts("DAK HYR host adapter tests: PASS");
    return 0;
}
