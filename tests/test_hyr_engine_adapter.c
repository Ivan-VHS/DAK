#include "dak/hyr/engine_adapter.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/hope_you_rise_combat.h"
#include "reaper/hope_you_rise_presentation.h"

#include <assert.h>
#include <string.h>

#define TEST_NS_PER_SECOND UINT64_C(1000000000)

typedef struct FakePlatform {
    int allowed;
    uint32_t read_calls;
    uint32_t submit_calls;
    uint32_t acquire_calls;
    uint32_t present_calls;
    uint32_t release_calls;
    uint64_t submitted_sequence;
    DakHyrInputEvent events[2];
    uint32_t event_count;
    uint32_t pixels[8u * 8u];
} FakePlatform;

static int fake_authorize(void *context, uint64_t session_id, uint64_t generation,
                          uint64_t epoch, uint64_t rights)
{
    FakePlatform *platform = (FakePlatform *)context;
    assert(session_id == 77u);
    assert(generation == 2u);
    assert(epoch == 3u);
    assert((rights & ~DAK_HYR_RIGHTS_ALL) == 0u);
    return platform->allowed != 0 ? 0 : 1;
}

static int fake_read_inputs(void *context, uint64_t after_sequence,
                            uint64_t first_tick, uint32_t lookahead,
                            DakHyrInputEvent *events, uint32_t capacity,
                            uint32_t *out_count)
{
    FakePlatform *platform = (FakePlatform *)context;
    uint32_t count = 0u;
    uint32_t index;
    (void)first_tick;
    (void)lookahead;
    ++platform->read_calls;
    if (out_count == NULL || (events == NULL && capacity != 0u)) return -1;
    for (index = 0u; index < platform->event_count; ++index) {
        if (platform->events[index].sequence > after_sequence) {
            if (count >= capacity) return -1;
            events[count++] = platform->events[index];
        }
    }
    *out_count = count;
    return 0;
}

static int fake_submit_inputs(void *context, const DakHyrInputEvent *events, uint32_t count)
{
    FakePlatform *platform = (FakePlatform *)context;
    ++platform->submit_calls;
    if (count > 0u) platform->submitted_sequence = events[count - 1u].sequence;
    return 0;
}

static int fake_acquire_surface(void *context, DakHyrSurface *out_surface)
{
    FakePlatform *platform = (FakePlatform *)context;
    ++platform->acquire_calls;
    if (out_surface == NULL) return -1;
    *out_surface = (DakHyrSurface){
        platform->pixels, sizeof(platform->pixels), 8u, 8u, 8u,
        DAK_HYR_HOST_PIXEL_ARGB8888
    };
    return 0;
}

static int fake_present(void *context, const DakHyrSurface *surface)
{
    FakePlatform *platform = (FakePlatform *)context;
    if (surface == NULL) return -1;
    ++platform->present_calls;
    return 0;
}

static void fake_release_surface(void *context, const DakHyrSurface *surface)
{
    FakePlatform *platform = (FakePlatform *)context;
    assert(surface != NULL);
    ++platform->release_calls;
}

static DakHyrPlatformOps make_platform_ops(FakePlatform *platform)
{
    DakHyrPlatformOps ops;
    memset(&ops, 0, sizeof(ops));
    ops.abi_version = DAK_HYR_PLATFORM_ABI_VERSION;
    ops.struct_size = (uint32_t)sizeof(ops);
    ops.context = platform;
    ops.authorize = fake_authorize;
    ops.read_input_batch = fake_read_inputs;
    ops.submit_input_batch = fake_submit_inputs;
    ops.acquire_surface = fake_acquire_surface;
    ops.present = fake_present;
    ops.release_surface = fake_release_surface;
    return ops;
}

static void test_dak_host_runs_real_hyr_world_and_software_renderer(void)
{
    FakePlatform platform;
    DakHyrPlatformOps platform_ops;
    DakHyrEngineAdapter adapter;
    DakHyrHostOps host_ops;
    DakHyrHostSession session;
    DakHyrFrameReport frame;
    HyrWorld *world;
    HyrHandle fighter;
    uint64_t hash_before = 0u;
    uint64_t hash_after = 0u;

    memset(&platform, 0, sizeof(platform));
    platform.allowed = 1;
    platform.event_count = 1u;
    platform.events[0] = (DakHyrInputEvent){
        1u, 1u, 0u, 1u, DAK_HYR_INPUT_KEY, 32u, 1, 0u
    };
    platform_ops = make_platform_ops(&platform);

    assert(dak_hyr_engine_adapter_init(
        &adapter, &platform_ops, UINT64_C(4242), 60u,
        (HyrCamera){0, 0, HYR_Q16_ONE}, UINT32_C(0xFF000000)
    ) == DAK_HYR_ENGINE_ADAPTER_OK);
    world = dak_hyr_engine_adapter_world(&adapter);
    assert(world != NULL);
    assert(hyr_world_state_hash(world, &hash_before) == HYR_OK);

    assert(hyr_entity_create(world, &fighter) == HYR_OK);
    assert(hyr_transform_set(world, fighter, (HyrTransform){
        4 * HYR_Q16_ONE, 4 * HYR_Q16_ONE, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_sprite_set(world, fighter, (HyrSprite){
        UINT32_C(0xFFFF0000), 4, 4, 0
    }) == HYR_OK);

    assert(dak_hyr_engine_adapter_get_host_ops(&adapter, &host_ops) ==
           DAK_HYR_ENGINE_ADAPTER_OK);
    assert(dak_hyr_host_session_init(
        &session, &host_ops, 77u, 2u, 3u, TEST_NS_PER_SECOND, 0u
    ) == DAK_HYR_HOST_OK);
    assert(dak_hyr_host_frame(
        &session, TEST_NS_PER_SECOND + UINT64_C(16666667), 4u, &frame
    ) == DAK_HYR_HOST_OK);

    assert(frame.frame_index == 1u);
    assert(frame.tick == 1u);
    assert(frame.simulation_steps == 1u);
    assert(frame.input_events == 1u);
    assert(frame.last_input_sequence == 1u);
    assert(platform.read_calls == 1u);
    assert(platform.submit_calls == 1u);
    assert(platform.submitted_sequence == 1u);
    assert(platform.acquire_calls == 1u);
    assert(platform.present_calls == 1u);
    assert(platform.release_calls == 1u);
    assert(platform.pixels[2u * 8u + 2u] == UINT32_C(0xFFFF0000));
    assert(platform.pixels[0] == UINT32_C(0xFF000000));
    assert(hyr_world_state_hash(world, &hash_after) == HYR_OK);
    assert(hash_before != hash_after);

    assert(dak_hyr_host_session_stop(&session) == DAK_HYR_HOST_OK);
    assert(dak_hyr_engine_adapter_stop(&adapter) == DAK_HYR_ENGINE_ADAPTER_OK);
    assert(dak_hyr_engine_adapter_world(&adapter) == NULL);
}

static void test_reaper_combat_and_presentation_libraries_are_linked(void)
{
    const ReaperHyrVec2 first = {0, 0};
    const ReaperHyrVec2 second = {3 * REAPER_HYR_Q16_ONE, 4 * REAPER_HYR_Q16_ONE};
    int32_t distance = 0;
    const HyrPresentationFrame frame = {0u, 0u, 8u, 8u, 4, 4, 2u, 0u, 0u};
    const HyrPresentationClip clip = {&frame, 1u, 0u, 0u};
    HyrPresentationPlayer player;

    assert(reaper_hyr_distance_q16(&first, &second, &distance) == REAPER_HYR_OK);
    assert(distance == 5 * REAPER_HYR_Q16_ONE);
    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    assert(player.is_playing == 1u);
    assert(player.frame_index == 0u);
}

static void test_rejects_incomplete_platform_and_bad_camera(void)
{
    FakePlatform platform;
    DakHyrPlatformOps ops;
    DakHyrEngineAdapter adapter;
    memset(&platform, 0, sizeof(platform));
    ops = make_platform_ops(&platform);
    ops.release_surface = NULL;
    assert(dak_hyr_engine_adapter_init(
        &adapter, &ops, 1u, 60u, (HyrCamera){0, 0, HYR_Q16_ONE}, 0u
    ) == DAK_HYR_ENGINE_ADAPTER_INVALID_ARGUMENT);

    ops = make_platform_ops(&platform);
    assert(dak_hyr_engine_adapter_init(
        &adapter, &ops, 1u, 60u, (HyrCamera){0, 0, 0}, 0u
    ) == DAK_HYR_ENGINE_ADAPTER_INVALID_ARGUMENT);
}

int main(void)
{
    test_dak_host_runs_real_hyr_world_and_software_renderer();
    test_reaper_combat_and_presentation_libraries_are_linked();
    test_rejects_incomplete_platform_and_bad_camera();
    return 0;
}
