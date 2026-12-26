#include "dak/desktop/application_launcher.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

typedef struct fake_broker {
    bool reject_signature;
    bool reject_authorization;
    dak_app_status spawn_result;
    uint32_t next_process_id;
    uint32_t verify_calls;
    uint32_t authorize_calls;
    uint32_t spawn_calls;
} fake_broker;

static dak_app_status verify_signature(
    void *context,
    const dak_app_descriptor_v1 *descriptor,
    const uint8_t *manifest,
    size_t manifest_bytes,
    const uint8_t *signature,
    size_t signature_bytes)
{
    fake_broker *broker = (fake_broker *)context;
    if (broker == NULL || descriptor == NULL || manifest == NULL ||
        manifest_bytes == 0u || signature == NULL || signature_bytes != 1u) {
        return DAK_APP_SIGNATURE_REJECTED;
    }
    ++broker->verify_calls;
    if (broker->reject_signature || signature[0] != 0x5au) {
        return DAK_APP_SIGNATURE_REJECTED;
    }
    return DAK_APP_OK;
}

static dak_app_status authorize(
    void *context,
    uint32_t caller_process,
    const dak_app_descriptor_v1 *descriptor,
    uint64_t granted_capabilities,
    bool user_approved)
{
    fake_broker *broker = (fake_broker *)context;
    if (broker == NULL || descriptor == NULL || caller_process == 0u ||
        !user_approved || granted_capabilities != descriptor->required_capabilities) {
        return DAK_APP_PERMISSION_DENIED;
    }
    ++broker->authorize_calls;
    return broker->reject_authorization
        ? DAK_APP_PERMISSION_DENIED : DAK_APP_OK;
}

static dak_app_status spawn_process(
    void *context,
    uint32_t caller_process,
    const dak_app_descriptor_v1 *descriptor,
    uint64_t granted_capabilities,
    uint32_t *new_process_id)
{
    fake_broker *broker = (fake_broker *)context;
    if (broker == NULL || descriptor == NULL || caller_process == 0u ||
        granted_capabilities != descriptor->required_capabilities ||
        new_process_id == NULL) return DAK_APP_SPAWN_FAILED;
    ++broker->spawn_calls;
    if (broker->spawn_result != DAK_APP_OK) return broker->spawn_result;
    *new_process_id = broker->next_process_id++;
    return DAK_APP_OK;
}

static dak_app_descriptor_v1 make_descriptor(void)
{
    dak_app_descriptor_v1 descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.struct_size = (uint32_t)sizeof(descriptor);
    descriptor.version = DAK_APP_LAUNCHER_ABI;
    (void)strcpy(descriptor.app_id, "files.manager");
    (void)strcpy(descriptor.display_name, "File Manager");
    (void)strcpy(descriptor.entry_path, "apps/files/main.elf");
    descriptor.app_version = 1u;
    descriptor.required_abi_version = 1u;
    descriptor.required_capabilities = UINT64_C(0x05);
    descriptor.maximum_image_bytes = 1024u * 1024u;
    descriptor.manifest_digest[0] = 0xA5u;
    return descriptor;
}

static int test_registration_requires_trusted_caller_and_signature(void)
{
    dak_app_launcher launcher;
    fake_broker broker = {0};
    dak_app_launcher_ops_v1 ops = {
        (uint32_t)sizeof(ops), DAK_APP_LAUNCHER_ABI,
        verify_signature, authorize, spawn_process
    };
    dak_app_descriptor_v1 descriptor = make_descriptor();
    const uint8_t manifest[] = "{\"schema\":\"duck.app.v1\"}";
    const uint8_t signature[] = {0x5au};

    CHECK(dak_app_launcher_init(&launcher, 1u, &ops, &broker) == DAK_APP_OK);
    CHECK(dak_app_launcher_register(&launcher, 42u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_PERMISSION_DENIED);
    broker.reject_signature = true;
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_SIGNATURE_REJECTED);
    CHECK(dak_app_launcher_find(&launcher, "files.manager") == NULL);
    broker.reject_signature = false;
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_OK);
    CHECK(dak_app_launcher_find(&launcher, "files.manager") != NULL);
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_ALREADY_REGISTERED);
    CHECK(broker.verify_calls == 2u);
    return 1;
}

static int test_launch_requires_approval_exact_capabilities_and_broker(void)
{
    dak_app_launcher launcher;
    fake_broker broker = {false, false, DAK_APP_OK, 100u, 0u, 0u, 0u};
    dak_app_launcher_ops_v1 ops = {
        (uint32_t)sizeof(ops), DAK_APP_LAUNCHER_ABI,
        verify_signature, authorize, spawn_process
    };
    dak_app_descriptor_v1 descriptor = make_descriptor();
    const uint8_t manifest[] = "canonical-manifest";
    const uint8_t signature[] = {0x5au};
    uint32_t process_id = 0u;

    CHECK(dak_app_launcher_init(&launcher, 1u, &ops, &broker) == DAK_APP_OK);
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) == DAK_APP_OK);
    CHECK(dak_app_launcher_launch(&launcher, 2u, "files.manager",
          descriptor.required_capabilities, false, &process_id) ==
          DAK_APP_USER_APPROVAL_REQUIRED);
    CHECK(broker.authorize_calls == 0u && broker.spawn_calls == 0u);
    CHECK(dak_app_launcher_launch(&launcher, 2u, "files.manager",
          UINT64_C(0x07), true, &process_id) == DAK_APP_CAPABILITY_MISMATCH);
    CHECK(dak_app_launcher_launch(&launcher, 2u, "files.manager",
          descriptor.required_capabilities, true, &process_id) == DAK_APP_OK);
    CHECK(process_id == 100u);
    CHECK(broker.authorize_calls == 1u && broker.spawn_calls == 1u);

    broker.reject_authorization = true;
    CHECK(dak_app_launcher_launch(&launcher, 2u, "files.manager",
          descriptor.required_capabilities, true, &process_id) ==
          DAK_APP_PERMISSION_DENIED);
    CHECK(broker.spawn_calls == 1u);
    return 1;
}

static int test_invalid_descriptors_and_unregister_are_rejected(void)
{
    dak_app_launcher launcher;
    fake_broker broker = {0};
    dak_app_launcher_ops_v1 ops = {
        (uint32_t)sizeof(ops), DAK_APP_LAUNCHER_ABI,
        verify_signature, authorize, spawn_process
    };
    dak_app_descriptor_v1 descriptor = make_descriptor();
    const uint8_t manifest[] = "manifest";
    const uint8_t signature[] = {0x5au};

    CHECK(dak_app_launcher_init(&launcher, 1u, &ops, &broker) == DAK_APP_OK);
    descriptor.entry_path[0] = '/';
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_INVALID_DESCRIPTOR);
    descriptor = make_descriptor();
    (void)strcpy(descriptor.entry_path, "apps/../bin/app.elf");
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_INVALID_DESCRIPTOR);
    descriptor = make_descriptor();
    descriptor.required_abi_version = 2u;
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) ==
          DAK_APP_ABI_UNSUPPORTED);
    descriptor = make_descriptor();
    CHECK(dak_app_launcher_register(&launcher, 1u, &descriptor,
          manifest, sizeof(manifest) - 1u, signature, sizeof(signature)) == DAK_APP_OK);
    CHECK(dak_app_launcher_unregister(&launcher, 42u, "files.manager") ==
          DAK_APP_PERMISSION_DENIED);
    CHECK(dak_app_launcher_unregister(&launcher, 1u, "files.manager") == DAK_APP_OK);
    CHECK(dak_app_launcher_find(&launcher, "files.manager") == NULL);
    CHECK(dak_app_launcher_unregister(&launcher, 1u, "missing.app") == DAK_APP_NOT_FOUND);
    return 1;
}

int main(void)
{
    if (!test_registration_requires_trusted_caller_and_signature() ||
        !test_launch_requires_approval_exact_capabilities_and_broker() ||
        !test_invalid_descriptors_and_unregister_are_rejected()) {
        return 1;
    }
    (void)puts("Duck application launcher tests passed");
    return 0;
}
