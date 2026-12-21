#include "dak/app_install_policy.h"

#include <stddef.h>
#include <string.h>

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_token(const char *value, size_t capacity, int allow_upper, int allow_dot, int allow_dash) {
    const size_t length = bounded_length(value, capacity);
    size_t index;
    if (length == 0u || length >= capacity) return 0;
    for (index = 0u; index < length; ++index) {
        const char ch = value[index];
        const int lower = ch >= 'a' && ch <= 'z';
        const int digit = ch >= '0' && ch <= '9';
        const int upper = allow_upper && ch >= 'A' && ch <= 'Z';
        const int dot = allow_dot && ch == '.';
        const int dash = allow_dash && (ch == '-' || ch == '_');
        if (!(lower || digit || upper || dot || dash)) return 0;
    }
    if (!(value[0] >= 'a' && value[0] <= 'z') &&
        !(allow_upper && value[0] >= 'A' && value[0] <= 'Z') &&
        !(value[0] >= '0' && value[0] <= '9')) return 0;
    return 1;
}

static int valid_repository(const char *value) {
    static const char prefix[] = "Ivan-VHS/";
    const size_t length = bounded_length(value, DAK_APP_INSTALL_REPOSITORY_CAPACITY);
    if (length <= sizeof(prefix) - 1u || length >= DAK_APP_INSTALL_REPOSITORY_CAPACITY) return 0;
    if (memcmp(value, prefix, sizeof(prefix) - 1u) != 0) return 0;
    return valid_token(value + sizeof(prefix) - 1u,
                       DAK_APP_INSTALL_REPOSITORY_CAPACITY - (sizeof(prefix) - 1u),
                       1, 1, 1);
}

static int valid_digest(const char *value) {
    size_t index;
    if (bounded_length(value, DAK_APP_INSTALL_DIGEST_CAPACITY) != 64u) return 0;
    for (index = 0u; index < 64u; ++index) {
        const char ch = value[index];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return 0;
    }
    return 1;
}

dak_app_install_status dak_app_install_validate_v1(
    const dak_app_install_manifest_v1 *manifest,
    const dak_app_install_policy_v1 *policy) {
    if (manifest == NULL || policy == NULL) return DAK_APP_INSTALL_INVALID_ARGUMENT;
    if (manifest->abi_version != DAK_APP_INSTALL_ABI_VERSION ||
        manifest->struct_size != (uint32_t)sizeof(*manifest) ||
        policy->abi_version != DAK_APP_INSTALL_ABI_VERSION ||
        policy->struct_size != (uint32_t)sizeof(*policy)) {
        return DAK_APP_INSTALL_INVALID_ARGUMENT;
    }
    if (!valid_token(manifest->package_id, DAK_APP_INSTALL_ID_CAPACITY, 0, 1, 1) ||
        !valid_token(manifest->version, DAK_APP_INSTALL_VERSION_CAPACITY, 1, 1, 1) ||
        !valid_token(manifest->target, DAK_APP_INSTALL_TARGET_CAPACITY, 0, 0, 1) ||
        !valid_repository(manifest->repository) || !valid_digest(manifest->sha256) ||
        manifest->release_sequence == 0u || manifest->payload_size == 0u ||
        manifest->format_version != 1u) {
        return DAK_APP_INSTALL_INVALID_MANIFEST;
    }
    if (bounded_length(policy->expected_target, DAK_APP_INSTALL_TARGET_CAPACITY) ==
        DAK_APP_INSTALL_TARGET_CAPACITY || policy->expected_target[0] == '\0' ||
        policy->maximum_payload_size == 0u) {
        return DAK_APP_INSTALL_INVALID_ARGUMENT;
    }
    if (strcmp(manifest->repository, "Ivan-VHS/DAK") == 0 ||
        strncmp(manifest->repository, "Ivan-VHS/", 9u) != 0) {
        return DAK_APP_INSTALL_UNTRUSTED_REPOSITORY;
    }
    if (strcmp(manifest->target, policy->expected_target) != 0) {
        return DAK_APP_INSTALL_WRONG_TARGET;
    }
    if (manifest->release_sequence <= policy->installed_sequence) {
        return DAK_APP_INSTALL_SEQUENCE_ROLLBACK;
    }
    if (manifest->security_epoch < policy->minimum_security_epoch) {
        return DAK_APP_INSTALL_SECURITY_EPOCH;
    }
    if (manifest->payload_size > policy->maximum_payload_size) {
        return DAK_APP_INSTALL_RESOURCE_LIMIT;
    }
    return DAK_APP_INSTALL_OK;
}

const char *dak_app_install_status_name_v1(dak_app_install_status status) {
    switch (status) {
    case DAK_APP_INSTALL_OK: return "ok";
    case DAK_APP_INSTALL_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_APP_INSTALL_INVALID_MANIFEST: return "invalid-manifest";
    case DAK_APP_INSTALL_UNTRUSTED_REPOSITORY: return "untrusted-repository";
    case DAK_APP_INSTALL_WRONG_TARGET: return "wrong-target";
    case DAK_APP_INSTALL_SEQUENCE_ROLLBACK: return "sequence-rollback";
    case DAK_APP_INSTALL_SECURITY_EPOCH: return "security-epoch";
    case DAK_APP_INSTALL_RESOURCE_LIMIT: return "resource-limit";
    default: return "unknown-status";
    }
}