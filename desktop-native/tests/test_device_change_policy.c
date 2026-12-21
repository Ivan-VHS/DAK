#ifdef NDEBUG
#undef NDEBUG
#endif

#include "device_change_policy.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(dak_device_change_check(1, 1, 1, 1) == DAK_DEVICE_CHANGE_ALLOW);
    assert(dak_device_change_available(1, 1, 1) == 1);
    assert(dak_device_change_available(1, 1, 0) == 0);

    assert(dak_device_change_check(0, 1, 1, 1) ==
           DAK_DEVICE_CHANGE_DENY_UNSUPPORTED_CLASS);
    assert(dak_device_change_check(1, 0, 1, 1) ==
           DAK_DEVICE_CHANGE_DENY_INVALID_ID);
    assert(dak_device_change_check(1, 1, 0, 1) ==
           DAK_DEVICE_CHANGE_DENY_NOT_ELEVATED);
    assert(dak_device_change_check(1, 1, 1, 0) ==
           DAK_DEVICE_CHANGE_DENY_NOT_CONFIRMED);

    assert(dak_device_change_check(-1, 1, 1, 1) ==
           DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT);
    assert(dak_device_change_check(1, 2, 1, 1) ==
           DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT);
    assert(dak_device_change_check(1, 1, 3, 1) ==
           DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT);
    assert(dak_device_change_check(1, 1, 1, -1) ==
           DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT);

    puts("DAK device-change admission policy tests passed");
    return 0;
}
