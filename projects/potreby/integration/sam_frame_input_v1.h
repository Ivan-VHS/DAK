#ifndef POTREBY_SAM_FRAME_INPUT_V1_H
#define POTREBY_SAM_FRAME_INPUT_V1_H

#include "dak/game/engine.h"
#include "../vendor/sam/ecosystem_frame_input_v1.h"

#include <stddef.h>

#if defined(__cplusplus)
static_assert(sizeof(EcosystemFrameInputV1) == sizeof(DakGameInputEvent),
              "SAM and DAK input ABI sizes differ");
static_assert(offsetof(EcosystemFrameInputV1, sequence) ==
                  offsetof(DakGameInputEvent, sequence),
              "SAM/DAK sequence offset mismatch");
static_assert(offsetof(EcosystemFrameInputV1, captured_monotonic_ns) ==
                  offsetof(DakGameInputEvent, captured_monotonic_ns),
              "SAM/DAK timestamp offset mismatch");
static_assert(offsetof(EcosystemFrameInputV1, device_id) ==
                  offsetof(DakGameInputEvent, device_id),
              "SAM/DAK device offset mismatch");
static_assert(offsetof(EcosystemFrameInputV1, code) ==
                  offsetof(DakGameInputEvent, code),
              "SAM/DAK code offset mismatch");
static_assert(offsetof(EcosystemFrameInputV1, value_x) ==
                  offsetof(DakGameInputEvent, value_x),
              "SAM/DAK value_x offset mismatch");
static_assert(offsetof(EcosystemFrameInputV1, value_y) ==
                  offsetof(DakGameInputEvent, value_y),
              "SAM/DAK value_y offset mismatch");
#else
_Static_assert(sizeof(EcosystemFrameInputV1) == sizeof(DakGameInputEvent),
               "SAM and DAK input ABI sizes differ");
_Static_assert(offsetof(EcosystemFrameInputV1, sequence) ==
                   offsetof(DakGameInputEvent, sequence),
               "SAM/DAK sequence offset mismatch");
_Static_assert(offsetof(EcosystemFrameInputV1, captured_monotonic_ns) ==
                   offsetof(DakGameInputEvent, captured_monotonic_ns),
               "SAM/DAK timestamp offset mismatch");
_Static_assert(offsetof(EcosystemFrameInputV1, device_id) ==
                   offsetof(DakGameInputEvent, device_id),
               "SAM/DAK device offset mismatch");
_Static_assert(offsetof(EcosystemFrameInputV1, code) ==
                   offsetof(DakGameInputEvent, code),
               "SAM/DAK code offset mismatch");
_Static_assert(offsetof(EcosystemFrameInputV1, value_x) ==
                   offsetof(DakGameInputEvent, value_x),
               "SAM/DAK value_x offset mismatch");
_Static_assert(offsetof(EcosystemFrameInputV1, value_y) ==
                   offsetof(DakGameInputEvent, value_y),
               "SAM/DAK value_y offset mismatch");
#endif

/* Convert the SAM v1 wire record into the DAK-owned queue event. */
static inline DakGameStatus potreby_sam_frame_input_v1_convert(
    const EcosystemFrameInputV1 *source,
    DakGameInputEvent *destination)
{
    if (source == NULL || destination == NULL) {
        return DAK_GAME_INVALID_ARGUMENT;
    }

    if (source->struct_size != (uint32_t)sizeof(*source) ||
        source->abi_major != 1U ||
        source->abi_minor != 0U ||
        source->reserved0 != 0U ||
        source->reserved1 != 0U ||
        source->sequence == 0U) {
        return DAK_GAME_ABI_MISMATCH;
    }

    destination->struct_size = (uint32_t)sizeof(*destination);
    destination->abi_major = DAK_GAME_ENGINE_ABI_MAJOR;
    destination->abi_minor = DAK_GAME_ENGINE_ABI_MINOR;
    destination->kind = source->kind;
    destination->reserved0 = 0U;
    destination->sequence = source->sequence;
    destination->captured_monotonic_ns = source->captured_monotonic_ns;
    destination->device_id = source->device_id;
    destination->code = source->code;
    destination->value_x = source->value_x;
    destination->value_y = source->value_y;
    destination->reserved1 = 0U;
    return DAK_GAME_OK;
}

static inline DakGameStatus potreby_sam_frame_input_v1_push(
    DakGameWorld *world,
    const EcosystemFrameInputV1 *source)
{
    DakGameInputEvent event;
    const DakGameStatus status =
        potreby_sam_frame_input_v1_convert(source, &event);

    if (status != DAK_GAME_OK) {
        return status;
    }
    return dak_game_input_push(world, &event);
}

#endif
