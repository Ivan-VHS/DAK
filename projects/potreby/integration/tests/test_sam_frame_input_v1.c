#include "potreby_sam_frame_input_v1.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void test_layout_and_conversion(void)
{
    const EcosystemFrameInputV1 source = {
        (uint32_t)sizeof(EcosystemFrameInputV1),
        1U,
        0U,
        (uint32_t)DAK_GAME_INPUT_KEY,
        0U,
        1U,
        UINT64_C(1000),
        UINT64_C(7),
        13U,
        -1,
        1,
        0U
    };
    DakGameInputEvent destination;

    assert(sizeof(EcosystemFrameInputV1) == 56U);
    assert(sizeof(DakGameInputEvent) == 56U);
    assert(potreby_sam_frame_input_v1_convert(&source, &destination) == DAK_GAME_OK);
    assert(destination.struct_size == (uint32_t)sizeof(destination));
    assert(destination.abi_major == DAK_GAME_ENGINE_ABI_MAJOR);
    assert(destination.abi_minor == DAK_GAME_ENGINE_ABI_MINOR);
    assert(destination.kind == source.kind);
    assert(destination.sequence == source.sequence);
    assert(destination.captured_monotonic_ns == source.captured_monotonic_ns);
    assert(destination.device_id == source.device_id);
    assert(destination.code == source.code);
    assert(destination.value_x == source.value_x);
    assert(destination.value_y == source.value_y);
    assert(destination.reserved0 == 0U);
    assert(destination.reserved1 == 0U);
}

static void test_rejects_invalid_wire_headers(void)
{
    EcosystemFrameInputV1 source = {
        (uint32_t)sizeof(EcosystemFrameInputV1),
        1U, 0U, (uint32_t)DAK_GAME_INPUT_KEY, 0U,
        1U, 1000U, 7U, 13U, 0, 0, 0U
    };
    DakGameInputEvent destination;

    assert(potreby_sam_frame_input_v1_convert(NULL, &destination) ==
           DAK_GAME_INVALID_ARGUMENT);
    assert(potreby_sam_frame_input_v1_convert(&source, NULL) ==
           DAK_GAME_INVALID_ARGUMENT);

    source.abi_major = 2U;
    assert(potreby_sam_frame_input_v1_convert(&source, &destination) ==
           DAK_GAME_ABI_MISMATCH);
    source.abi_major = 1U;
    source.abi_minor = 1U;
    assert(potreby_sam_frame_input_v1_convert(&source, &destination) ==
           DAK_GAME_ABI_MISMATCH);
    source.abi_minor = 0U;
    source.sequence = 0U;
    assert(potreby_sam_frame_input_v1_convert(&source, &destination) ==
           DAK_GAME_ABI_MISMATCH);
    source.sequence = 1U;
    source.reserved1 = 1U;
    assert(potreby_sam_frame_input_v1_convert(&source, &destination) ==
           DAK_GAME_ABI_MISMATCH);
}

static void test_pushes_into_the_dak_input_queue(void)
{
    DakGameWorld world;
    DakGameWorldConfig config;
    DakGameEntitySlot entities[4];
    DakGameInputEvent inputs[4];
    DakGameEvent events[4];
    DakGameInputEvent received;
    EcosystemFrameInputV1 source = {
        (uint32_t)sizeof(EcosystemFrameInputV1),
        1U, 0U, (uint32_t)DAK_GAME_INPUT_BUTTON, 0U,
        1U, 1000U, 7U, 5U, 1, 0, 0U
    };

    memset(&config, 0, sizeof(config));
    config.struct_size = (uint32_t)sizeof(config);
    config.abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    config.abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    config.tick_rate_hz = 60U;
    config.max_substeps_per_advance = 4U;
    config.max_backlog_ticks = 8U;
    config.max_frame_delta_ns = DAK_GAME_ENGINE_MAX_FRAME_DELTA_NS;
    config.world_generation = 1U;

    assert(dak_game_world_init(&world, &config, entities, 4U, inputs, 4U,
                               events, 4U) == DAK_GAME_OK);
    assert(potreby_sam_frame_input_v1_push(&world, &source) == DAK_GAME_OK);
    assert(dak_game_input_pop(&world, &received) == DAK_GAME_OK);
    assert(received.sequence == source.sequence);
    assert(received.kind == source.kind);
    assert(received.device_id == source.device_id);
    assert(received.value_x == source.value_x);
    assert(dak_game_world_shutdown(&world) == DAK_GAME_OK);
}

int main(void)
{
    test_layout_and_conversion();
    test_rejects_invalid_wire_headers();
    test_pushes_into_the_dak_input_queue();
    return 0;
}
