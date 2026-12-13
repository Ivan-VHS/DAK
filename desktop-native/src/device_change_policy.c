#include "device_change_policy.h"

static int valid_flag(int value)
{
    return value == 0 || value == 1;
}

dak_device_change_denial dak_device_change_check(
    int supported_class,
    int valid_instance_id,
    int elevated_admin,
    int operator_confirmed)
{
    if (!valid_flag(supported_class) || !valid_flag(valid_instance_id) ||
        !valid_flag(elevated_admin) || !valid_flag(operator_confirmed)) {
        return DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT;
    }
    if (!supported_class) return DAK_DEVICE_CHANGE_DENY_UNSUPPORTED_CLASS;
    if (!valid_instance_id) return DAK_DEVICE_CHANGE_DENY_INVALID_ID;
    if (!elevated_admin) return DAK_DEVICE_CHANGE_DENY_NOT_ELEVATED;
    if (!operator_confirmed) return DAK_DEVICE_CHANGE_DENY_NOT_CONFIRMED;
    return DAK_DEVICE_CHANGE_ALLOW;
}

int dak_device_change_available(
    int supported_class,
    int valid_instance_id,
    int elevated_admin)
{
    return dak_device_change_check(
        supported_class, valid_instance_id, elevated_admin, 1) ==
        DAK_DEVICE_CHANGE_ALLOW;
}
