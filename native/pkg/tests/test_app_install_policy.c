#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/app_install_policy.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_app_install_manifest_v1 make_manifest(void) {
    dak_app_install_manifest_v1 manifest;
    memset(&manifest, 0, sizeof(manifest));
    manifest.abi_version = DAK_APP_INSTALL_ABI_VERSION;
    manifest.struct_size = (uint32_t)sizeof(manifest);
    (void)snprintf(manifest.package_id, sizeof(manifest.package_id), "%s", "reaper-studio");
    (void)snprintf(manifest.version, sizeof(manifest.version), "%s", "1.2.3");
    (void)snprintf(manifest.target, sizeof(manifest.target), "%s", "linux-x86_64");
    (void)snprintf(manifest.repository, sizeof(manifest.repository), "%s", "Ivan-VHS/Reaper");
    (void)memset(manifest.sha256, 'a', 64u);
    manifest.sha256[64] = '\0';
    manifest.release_sequence = 42u;
    manifest.payload_size = 4096u;
    manifest.security_epoch = 3u;
    manifest.format_version = 1u;
    return manifest;
}

static dak_app_install_policy_v1 make_policy(void) {
    dak_app_install_policy_v1 policy;
    memset(&policy, 0, sizeof(policy));
    policy.abi_version = DAK_APP_INSTALL_ABI_VERSION;
    policy.struct_size = (uint32_t)sizeof(policy);
    (void)snprintf(policy.expected_target, sizeof(policy.expected_target), "%s", "linux-x86_64");
    policy.installed_sequence = 41u;
    policy.maximum_payload_size = 8192u;
    policy.minimum_security_epoch = 2u;
    return policy;
}

int main(void) {
    dak_app_install_manifest_v1 manifest = make_manifest();
    dak_app_install_policy_v1 policy = make_policy();
    assert(dak_app_install_validate_v1(NULL, &policy) == DAK_APP_INSTALL_INVALID_ARGUMENT);
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_OK);

    policy.expected_target[0] = 'w';
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_WRONG_TARGET);
    policy = make_policy();
    policy.installed_sequence = 42u;
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_SEQUENCE_ROLLBACK);
    policy = make_policy();
    policy.maximum_payload_size = 1024u;
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_RESOURCE_LIMIT);
    policy = make_policy();
    policy.minimum_security_epoch = 4u;
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_SECURITY_EPOCH);
    policy = make_policy();
    manifest.sha256[4] = 'G';
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_INVALID_MANIFEST);
    manifest = make_manifest();
    (void)snprintf(manifest.repository, sizeof(manifest.repository), "%s", "attacker/Reaper");
    assert(dak_app_install_validate_v1(&manifest, &policy) == DAK_APP_INSTALL_INVALID_MANIFEST);
    puts("DAK IVHS app-install policy tests passed");
    return 0;
}