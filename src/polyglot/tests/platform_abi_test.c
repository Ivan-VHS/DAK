#include "duck_platform_abi.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
                      __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main(void)
{
    static const char module_id[] = "duck.graphics.renderer";
    static const char module_version[] = "2.1.0";
    static const uint8_t payload[] = {1u, 2u, 3u, 4u};
    duck_platform_module_v2 module = {
        DUCK_PLATFORM_ABI_VERSION,
        (uint32_t)sizeof(duck_platform_module_v2),
        module_id, (uint32_t)(sizeof(module_id) - 1u),
        module_version, (uint32_t)(sizeof(module_version) - 1u),
        UINT64_C(0x03), UINT64_C(0x0c), DUCK_PLATFORM_MODULE_HOSTED, 0u
    };
    duck_platform_buffer_v2 buffer = {
        DUCK_PLATFORM_ABI_VERSION, (uint32_t)sizeof(duck_platform_buffer_v2),
        payload, sizeof(payload), sizeof(payload), 0u, 0u
    };
    duck_platform_event_v2 event = {
        DUCK_PLATFORM_ABI_VERSION, (uint32_t)sizeof(duck_platform_event_v2),
        DUCK_PLATFORM_EVENT_WINDOW, 0u, 1u, 100u, 7u, 11u,
        payload, (uint32_t)sizeof(payload), 0u
    };
    uint64_t enabled_optional = UINT64_C(0xffff);

    CHECK(duck_platform_abi_version() == DUCK_PLATFORM_ABI_VERSION);
    CHECK(duck_platform_validate_module_v2(&module) == DUCK_PLATFORM_OK);
    CHECK(duck_platform_authorize_module_v2(&module, UINT64_C(0x07),
                                             &enabled_optional) == DUCK_PLATFORM_OK);
    CHECK(enabled_optional == UINT64_C(0x04));
    CHECK(duck_platform_authorize_module_v2(&module, UINT64_C(0x01),
                                             &enabled_optional) ==
          DUCK_PLATFORM_E_CAPABILITY_DENIED);
    CHECK(enabled_optional == 0u);

    module.module_id_bytes = DUCK_PLATFORM_MODULE_ID_MAX + 1u;
    CHECK(duck_platform_validate_module_v2(&module) == DUCK_PLATFORM_E_INVALID_MODULE_ID);
    module.module_id_bytes = (uint32_t)(sizeof(module_id) - 1u);
    module.required_capabilities = UINT64_C(0x01);
    module.optional_capabilities = UINT64_C(0x01);
    CHECK(duck_platform_validate_module_v2(&module) == DUCK_PLATFORM_E_INVALID_FLAGS);
    module.optional_capabilities = UINT64_C(0x0c);
    module.flags = DUCK_PLATFORM_MODULE_HOSTED | DUCK_PLATFORM_MODULE_FREESTANDING;
    CHECK(duck_platform_validate_module_v2(&module) == DUCK_PLATFORM_E_INVALID_FLAGS);
    module.flags = DUCK_PLATFORM_MODULE_HOSTED;

    CHECK(duck_platform_validate_buffer_v2(&buffer, 16u) == DUCK_PLATFORM_OK);
    buffer.data = NULL;
    CHECK(duck_platform_validate_buffer_v2(&buffer, 16u) == DUCK_PLATFORM_E_INVALID_BUFFER);
    buffer.data = payload;
    buffer.size_bytes = 5u;
    CHECK(duck_platform_validate_buffer_v2(&buffer, 16u) == DUCK_PLATFORM_E_INVALID_BUFFER);
    buffer.size_bytes = 4u;
    buffer.capacity_bytes = DUCK_PLATFORM_BUFFER_MAX + 1u;
    CHECK(duck_platform_validate_buffer_v2(&buffer, 0u) == DUCK_PLATFORM_E_LIMIT_EXCEEDED);

    CHECK(duck_platform_validate_event_v2(&event) == DUCK_PLATFORM_OK);
    event.flags = 1u;
    CHECK(duck_platform_validate_event_v2(&event) == DUCK_PLATFORM_E_INVALID_EVENT);
    event.flags = 0u;
    event.sequence = 0u;
    CHECK(duck_platform_validate_event_v2(&event) == DUCK_PLATFORM_E_INVALID_EVENT);
    event.sequence = 1u;
    event.payload_bytes = DUCK_PLATFORM_EVENT_PAYLOAD_MAX + 1u;
    CHECK(duck_platform_validate_event_v2(&event) == DUCK_PLATFORM_E_LIMIT_EXCEEDED);
    CHECK(duck_platform_validate_event_v2(NULL) == DUCK_PLATFORM_E_NULL_ARGUMENT);
    CHECK(duck_platform_status_name(DUCK_PLATFORM_E_CAPABILITY_DENIED)[0] == 'c');
    return 0;
}
