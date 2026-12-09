#ifndef DAK_DEVICE_CHANGE_POLICY_H
#define DAK_DEVICE_CHANGE_POLICY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DAK_DEVICE_CHANGE_ALLOW = 0,
    DAK_DEVICE_CHANGE_DENY_INVALID_ARGUMENT = 1,
    DAK_DEVICE_CHANGE_DENY_UNSUPPORTED_CLASS = 2,
    DAK_DEVICE_CHANGE_DENY_INVALID_ID = 3,
    DAK_DEVICE_CHANGE_DENY_NOT_ELEVATED = 4,
    DAK_DEVICE_CHANGE_DENY_NOT_CONFIRMED = 5
} dak_device_change_denial;

/*
 * Evaluate the host-side admission gates. This helper performs no platform
 * calls and grants no authority; the Windows adapter must still revalidate
 * the device class and elevation immediately before calling SetupAPI.
 */
dak_device_change_denial dak_device_change_check(
    int supported_class,
    int valid_instance_id,
    int elevated_admin,
    int operator_confirmed
);

/* Inventory hint: indicates whether a later confirmed change can be offered. */
int dak_device_change_available(
    int supported_class,
    int valid_instance_id,
    int elevated_admin
);

#ifdef __cplusplus
}
#endif

#endif
