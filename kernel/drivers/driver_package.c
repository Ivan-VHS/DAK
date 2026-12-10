#include "driver_package.h"

static int package_name_valid(const char name[DAK_DRIVER_NAME_MAX]) {
    if (name == NULL || name[0] == '\0') return 0;
    for (size_t index = 0u; index < DAK_DRIVER_NAME_MAX; ++index) {
        if (name[index] == '\0') return 1;
    }
    return 0;
}

static int field_matches_u16(uint16_t expected, uint16_t actual) {
    return expected == DAK_ID_ANY_U16 || expected == actual;
}
static int field_matches_u8(uint8_t expected, uint8_t actual) {
    return expected == DAK_ID_ANY_U8 || expected == actual;
}
static int device_id_matches(
    const dak_device_id *expected, const dak_device_id *actual
) {
    return field_matches_u16(expected->bus, actual->bus) &&
        field_matches_u16(expected->vendor, actual->vendor) &&
        field_matches_u16(expected->device, actual->device) &&
        field_matches_u16(expected->subvendor, actual->subvendor) &&
        field_matches_u16(expected->subdevice, actual->subdevice) &&
        field_matches_u8(expected->class_code, actual->class_code) &&
        field_matches_u8(expected->subclass, actual->subclass) &&
        field_matches_u8(expected->programming_interface,
                         actual->programming_interface);
}

static int manifest_valid(const dak_driver_package_manifest *manifest) {
    if (manifest == NULL ||
        manifest->struct_size < sizeof(*manifest) ||
        manifest->manifest_abi != DAK_DRIVER_PACKAGE_ABI_VERSION ||
        manifest->driver_abi_version != DAK_DRIVER_ABI_VERSION ||
        manifest->kernel_abi_min > manifest->kernel_abi_max ||
        manifest->signature_algorithm != DAK_DRIVER_SIGNATURE_ED25519 ||
        manifest->signature_length != DAK_DRIVER_PACKAGE_SIGNATURE_MAX ||
        manifest->match_count == 0u ||
        manifest->match_count > DAK_DRIVER_PACKAGE_MATCH_MAX ||
        !package_name_valid(manifest->name) ||
        manifest->architecture == DAK_ARCH_UNKNOWN) return 0;
    return 1;
}

void dak_driver_package_manager_init(
    dak_driver_package_manager *manager,
    const dak_driver_package_ops *ops
) {
    if (manager == NULL) return;
    manager->ops.context = ops != NULL ? ops->context : NULL;
    manager->ops.verify_signature_and_digest =
        ops != NULL ? ops->verify_signature_and_digest : NULL;
    manager->ops.stage = ops != NULL ? ops->stage : NULL;
    manager->ops.activate = ops != NULL ? ops->activate : NULL;
    manager->ops.self_test = ops != NULL ? ops->self_test : NULL;
    manager->ops.commit = ops != NULL ? ops->commit : NULL;
    manager->ops.rollback = ops != NULL ? ops->rollback : NULL;
    manager->generation = 0u;
    manager->state = DAK_DRIVER_PACKAGE_IDLE;
    manager->last_status = DAK_DRIVER_PACKAGE_OK;
    manager->in_transaction = 0u;
}

int dak_driver_package_compatible(
    const dak_driver_package_manifest *manifest,
    const dak_driver_package_target *target
) {
    if (!manifest_valid(manifest) || target == NULL ||
        target->architecture == DAK_ARCH_UNKNOWN ||
        manifest->architecture != target->architecture ||
        target->kernel_abi_version < manifest->kernel_abi_min ||
        target->kernel_abi_version > manifest->kernel_abi_max) return 0;

    for (uint32_t index = 0u; index < manifest->match_count; ++index) {
        if (device_id_matches(
                &manifest->matches[index].id, &target->device_id)) return 1;
    }
    return 0;
}

static dak_driver_package_status rollback_transaction(
    dak_driver_package_manager *manager,
    const char *name,
    dak_driver_package_status failure
) {
    const int rolled_back =
        manager->ops.rollback(manager->ops.context, name);
    manager->state = rolled_back != 0
        ? DAK_DRIVER_PACKAGE_ROLLED_BACK : DAK_DRIVER_PACKAGE_DEGRADED;
    manager->last_status = rolled_back != 0
        ? failure : DAK_DRIVER_PACKAGE_ROLLBACK_FAILED;
    manager->in_transaction = 0u;
    return manager->last_status;
}

dak_driver_package_status dak_driver_package_install(
    dak_driver_package_manager *manager,
    const dak_driver_package_manifest *manifest,
    const void *payload,
    size_t payload_length,
    const dak_driver_package_target *target
) {
    if (manager == NULL || !manifest_valid(manifest) ||
        payload == NULL || payload_length == 0u || target == NULL ||
        manager->ops.verify_signature_and_digest == NULL ||
        manager->ops.stage == NULL || manager->ops.activate == NULL ||
        manager->ops.self_test == NULL || manager->ops.commit == NULL ||
        manager->ops.rollback == NULL) {
        return DAK_DRIVER_PACKAGE_INVALID_ARGUMENT;
    }
    if (manager->in_transaction != 0u) return DAK_DRIVER_PACKAGE_BUSY;
    if (!dak_driver_package_compatible(manifest, target)) {
        manager->last_status = DAK_DRIVER_PACKAGE_INCOMPATIBLE;
        return manager->last_status;
    }

    manager->in_transaction = 1u;
    manager->state = DAK_DRIVER_PACKAGE_VALIDATING;
    if (!manager->ops.verify_signature_and_digest(
            manager->ops.context, manifest, payload, payload_length)) {
        manager->state = DAK_DRIVER_PACKAGE_IDLE;
        manager->last_status = DAK_DRIVER_PACKAGE_UNTRUSTED;
        manager->in_transaction = 0u;
        return manager->last_status;
    }

    if (!manager->ops.stage(
            manager->ops.context, manifest, payload, payload_length)) {
        return rollback_transaction(
            manager, manifest->name, DAK_DRIVER_PACKAGE_STAGE_FAILED);
    }
    manager->state = DAK_DRIVER_PACKAGE_STAGED;

    if (!manager->ops.activate(manager->ops.context, manifest->name)) {
        return rollback_transaction(
            manager, manifest->name, DAK_DRIVER_PACKAGE_ACTIVATE_FAILED);
    }
    manager->state = DAK_DRIVER_PACKAGE_ACTIVATED;

    if (!manager->ops.self_test(
            manager->ops.context, manifest->name, &target->device_id)) {
        return rollback_transaction(
            manager, manifest->name, DAK_DRIVER_PACKAGE_SELF_TEST_FAILED);
    }
    manager->state = DAK_DRIVER_PACKAGE_TESTED;

    if (!manager->ops.commit(manager->ops.context, manifest->name)) {
        return rollback_transaction(
            manager, manifest->name, DAK_DRIVER_PACKAGE_COMMIT_FAILED);
    }
    if (manager->generation == UINT64_MAX) {
        return rollback_transaction(
            manager, manifest->name, DAK_DRIVER_PACKAGE_COMMIT_FAILED);
    }
    ++manager->generation;
    manager->state = DAK_DRIVER_PACKAGE_COMMITTED;
    manager->last_status = DAK_DRIVER_PACKAGE_OK;
    manager->in_transaction = 0u;
    return DAK_DRIVER_PACKAGE_OK;
}
