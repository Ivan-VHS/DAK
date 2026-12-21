#include "dak/game/engine.h"
#include "ecosystem_frame_input_v1.h"
#include "ecosystem_loop_modifiers_v1.h"

#include <stddef.h>
#include <stdio.h>

_Static_assert(sizeof(DakGameInputEvent) == sizeof(EcosystemFrameInputV1),
    "Duck OS game input and Ecosystem FrameInput sizes differ");
_Static_assert(offsetof(DakGameInputEvent, struct_size) == offsetof(EcosystemFrameInputV1, struct_size),
    "struct_size offset differs");
_Static_assert(offsetof(DakGameInputEvent, abi_major) == offsetof(EcosystemFrameInputV1, abi_major),
    "abi_major offset differs");
_Static_assert(offsetof(DakGameInputEvent, abi_minor) == offsetof(EcosystemFrameInputV1, abi_minor),
    "abi_minor offset differs");
_Static_assert(offsetof(DakGameInputEvent, kind) == offsetof(EcosystemFrameInputV1, kind),
    "kind offset differs");
_Static_assert(offsetof(DakGameInputEvent, sequence) == offsetof(EcosystemFrameInputV1, sequence),
    "sequence offset differs");
_Static_assert(offsetof(DakGameInputEvent, captured_monotonic_ns)
    == offsetof(EcosystemFrameInputV1, captured_monotonic_ns),
    "captured_monotonic_ns offset differs");
_Static_assert(offsetof(DakGameInputEvent, device_id) == offsetof(EcosystemFrameInputV1, device_id),
    "device_id offset differs");
_Static_assert(offsetof(DakGameInputEvent, code) == offsetof(EcosystemFrameInputV1, code),
    "code offset differs");
_Static_assert(offsetof(DakGameInputEvent, value_x) == offsetof(EcosystemFrameInputV1, value_x),
    "value_x offset differs");
_Static_assert(offsetof(DakGameInputEvent, value_y) == offsetof(EcosystemFrameInputV1, value_y),
    "value_y offset differs");
_Static_assert(sizeof(EcosystemLoopModifiersV1) == 12,
    "LoopModifiers native ABI size differs");

int main(void)
{
    puts("DAK_ECOSYSTEM_ABI_V1:PASS");
    return 0;
}
