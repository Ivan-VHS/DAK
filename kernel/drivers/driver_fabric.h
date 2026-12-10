#ifndef DAK_DRIVER_FABRIC_H
#define DAK_DRIVER_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DRIVER_FABRIC_ABI 1u
#define DAK_DRIVER_FABRIC_MAX_COMPONENTS 64u
#define DAK_DRIVER_FABRIC_MAX_CAPABILITIES 16u
#define DAK_DRIVER_FABRIC_ID_BYTES 64u

typedef enum dak_driver_role {
    DAK_DRIVER_ROLE_CORE = 1,
    DAK_DRIVER_ROLE_BUS,
    DAK_DRIVER_ROLE_DEVICE,
    DAK_DRIVER_ROLE_PROTOCOL,
    DAK_DRIVER_ROLE_FEATURE
} dak_driver_role;

typedef enum dak_driver_trust {
    DAK_DRIVER_TRUST_UNKNOWN = 0,
    DAK_DRIVER_TRUST_VERIFIED = 1,
    DAK_DRIVER_TRUST_REVOKED = 2
} dak_driver_trust;

typedef struct dak_driver_component {
    const char *component_id;
    const char *abi;
    const char *architecture;
    const char *bus;
    const char *digest_sha256;
    const char *provides[DAK_DRIVER_FABRIC_MAX_CAPABILITIES];
    size_t provides_count;
    const char *requires[DAK_DRIVER_FABRIC_MAX_CAPABILITIES];
    size_t requires_count;
    dak_driver_role role;
    dak_driver_trust trust;
} dak_driver_component;

typedef struct dak_driver_target {
    const char *abi;
    const char *architecture;
    const char *bus;
} dak_driver_target;

typedef enum dak_driver_check {
    DAK_DRIVER_CHECK_ACCEPT = 0,
    DAK_DRIVER_CHECK_INVALID,
    DAK_DRIVER_CHECK_UNTRUSTED,
    DAK_DRIVER_CHECK_ABI_MISMATCH,
    DAK_DRIVER_CHECK_ARCH_MISMATCH,
    DAK_DRIVER_CHECK_BUS_MISMATCH,
    DAK_DRIVER_CHECK_MISSING_CAPABILITY
} dak_driver_check;

/* Metadata admission only. This function never maps or starts a driver. */
dak_driver_check dak_driver_component_check(
    const dak_driver_component *component,
    const dak_driver_target *target,
    const dak_driver_component *selected,
    size_t selected_count
);

#ifdef __cplusplus
}
#endif
#endif
