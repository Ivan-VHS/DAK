#include "driver_package.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct fake_deploy {
    int verify_ok;
    int stage_ok;
    int activate_ok;
    int test_ok;
    int commit_ok;
    unsigned staged;
    unsigned activated;
    unsigned tested;
    unsigned committed;
    unsigned rollbacks;
} fake_deploy;

static int verify(void *context, const dak_driver_package_manifest *manifest,
                  const void *payload, size_t length) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)manifest;
    return fake->verify_ok && payload != NULL && length == 4u;
}
static int stage(void *context, const dak_driver_package_manifest *manifest,
                 const void *payload, size_t length) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)manifest; (void)payload; (void)length;
    ++fake->staged; return fake->stage_ok;
}
static int activate(void *context, const char *name) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)name; ++fake->activated; return fake->activate_ok;
}
static int self_test(void *context, const char *name, const dak_device_id *id) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)name; (void)id; ++fake->tested; return fake->test_ok;
}
static int commit(void *context, const char *name) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)name; ++fake->committed; return fake->commit_ok;
}
static int rollback(void *context, const char *name) {
    fake_deploy *fake = (fake_deploy *)context;
    (void)name; ++fake->rollbacks; return 1;
}
static dak_driver_package_manifest make_manifest(void) {
    dak_driver_package_manifest manifest = {0};
    manifest.struct_size = sizeof(manifest);
    manifest.manifest_abi = DAK_DRIVER_PACKAGE_ABI_VERSION;
    manifest.driver_abi_version = DAK_DRIVER_ABI_VERSION;
    manifest.kernel_abi_min = 1u;
    manifest.kernel_abi_max = 3u;
    manifest.version_major = 1u;
    manifest.signature_algorithm = DAK_DRIVER_SIGNATURE_ED25519;
    manifest.signature_length = DAK_DRIVER_PACKAGE_SIGNATURE_MAX;
    manifest.match_count = 1u;
    manifest.architecture = DAK_ARCH_X86_64;
    memcpy(manifest.name, "test-nvme", 10u);
    manifest.matches[0].id.bus = DAK_BUS_PCI;
    manifest.matches[0].id.vendor = 0x1234u;
    manifest.matches[0].id.device = DAK_ID_ANY_U16;
    manifest.matches[0].id.class_code = 0x01u;
    manifest.matches[0].id.subclass = 0x08u;
    manifest.matches[0].id.programming_interface = 0x02u;
    return manifest;
}
static dak_driver_package_ops make_ops(fake_deploy *fake) {
    dak_driver_package_ops ops = {
        fake, verify, stage, activate, self_test, commit, rollback
    };
    return ops;
}
static int test_compatibility_and_commit(void) {
    fake_deploy fake = {1, 1, 1, 1, 1, 0u, 0u, 0u, 0u, 0u, 0u};
    dak_driver_package_ops ops = make_ops(&fake);
    dak_driver_package_manager manager;
    dak_driver_package_manifest manifest = make_manifest();
    dak_driver_package_target target = {0};
    const uint8_t payload[4] = {1u, 2u, 3u, 4u};
    dak_driver_package_manager_init(&manager, &ops);
    target.architecture = DAK_ARCH_X86_64;
    target.kernel_abi_version = 2u;
    target.device_id.bus = DAK_BUS_PCI;
    target.device_id.vendor = 0x1234u;
    target.device_id.device = 0x5678u;
    target.device_id.class_code = 0x01u;
    target.device_id.subclass = 0x08u;
    target.device_id.programming_interface = 0x02u;

    CHECK(dak_driver_package_compatible(&manifest, &target) == 1);
    CHECK(dak_driver_package_install(
        &manager, &manifest, payload, sizeof(payload), &target) ==
        DAK_DRIVER_PACKAGE_OK);
    CHECK(manager.state == DAK_DRIVER_PACKAGE_COMMITTED);
    CHECK(manager.generation == 1u);
    CHECK(fake.staged == 1u && fake.activated == 1u &&
          fake.tested == 1u && fake.committed == 1u && fake.rollbacks == 0u);
    return 1;
}
static int test_reject_and_rollback(void) {
    fake_deploy fake = {1, 1, 1, 0, 1, 0u, 0u, 0u, 0u, 0u, 0u};
    dak_driver_package_ops ops = make_ops(&fake);
    dak_driver_package_manager manager;
    dak_driver_package_manifest manifest = make_manifest();
    dak_driver_package_target target = {0};
    const uint8_t payload[4] = {1u, 2u, 3u, 4u};
    dak_driver_package_manager_init(&manager, &ops);
    target.architecture = DAK_ARCH_X86_64;
    target.kernel_abi_version = 2u;
    target.device_id.bus = DAK_BUS_PCI;
    target.device_id.vendor = 0x1234u;
    target.device_id.device = 0x5678u;
    target.device_id.class_code = 0x01u;
    target.device_id.subclass = 0x08u;
    target.device_id.programming_interface = 0x02u;

    CHECK(dak_driver_package_install(
        &manager, &manifest, payload, sizeof(payload), &target) ==
        DAK_DRIVER_PACKAGE_SELF_TEST_FAILED);
    CHECK(manager.state == DAK_DRIVER_PACKAGE_ROLLED_BACK);
    CHECK(manager.generation == 0u && fake.rollbacks == 1u);

    fake.verify_ok = 0;
    CHECK(dak_driver_package_install(
        &manager, &manifest, payload, sizeof(payload), &target) ==
        DAK_DRIVER_PACKAGE_UNTRUSTED);
    CHECK(fake.staged == 2u && fake.rollbacks == 1u);
    target.architecture = DAK_ARCH_ARM64;
    CHECK(dak_driver_package_install(
        &manager, &manifest, payload, sizeof(payload), &target) ==
        DAK_DRIVER_PACKAGE_INCOMPATIBLE);
    return 1;
}
int main(void) {
    if (!test_compatibility_and_commit() || !test_reject_and_rollback()) return 1;
    puts("DAK signed driver package transaction tests passed");
    return 0;
}
