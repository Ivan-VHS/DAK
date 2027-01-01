#include "oplage/device_inventory.h"

#include <assert.h>
#include <stddef.h>

int main(void)
{
    size_t count = 0u;
    char error[256];

#ifdef _WIN32
    oplage_device_result result = oplage_device_inventory_read(
        NULL, 0u, &count, error, sizeof(error));
    assert(result == OPLAGE_DEVICE_BUFFER_TOO_SMALL ||
           result == OPLAGE_DEVICE_OK);
    assert(count <= OPLAGE_DEVICE_INVENTORY_MAX);
#else
    oplage_device_result result = oplage_device_inventory_read(
        NULL, 0u, &count, error, sizeof(error));
    assert(result == OPLAGE_DEVICE_PLATFORM_UNAVAILABLE);
    assert(count == 0u);
#endif

    assert(oplage_device_inventory_read(NULL, 1u, &count,
        error, sizeof(error)) == OPLAGE_DEVICE_INVALID_ARGUMENT);
    assert(oplage_device_result_name(OPLAGE_DEVICE_OK)[0] == 'o');
    return 0;
}
