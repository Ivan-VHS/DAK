#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/system_programs.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct MockHost {
    uint32_t calls;
    int violate_output_size;
} MockHost;

static int mock_dispatch(void *context, DakSystemOperation operation,
                         const void *input, size_t input_size,
                         void *output, size_t output_capacity,
                         size_t *output_size) {
    MockHost *mock = (MockHost *)context;
    uint64_t current_id = UINT64_C(4242);
    (void)input;
    (void)input_size;
    ++mock->calls;

    if (operation != DAK_SYSTEM_PROCESS_CURRENT_ID) return -1;
    if (mock->violate_output_size != 0) {
        *output_size = output_capacity + 1U;
        return 0;
    }
    if (output_capacity < sizeof(current_id) || output == NULL) return -1;
    memcpy(output, &current_id, sizeof(current_id));
    *output_size = sizeof(current_id);
    return 0;
}

static void test_three_program_registry(void) {
    static const uint32_t expected_records[] = {361U, 132U, 70U};
    static const size_t expected_category_counts[] = {13U, 5U, 2U};
    static const DakSystemProgramId expected_ids[] = {
        DAK_SYSTEM_PROGRAM_CORE,
        DAK_SYSTEM_PROGRAM_STORAGE,
        DAK_SYSTEM_PROGRAM_NET
    };
    uint32_t total = 0U;

    assert(dak_system_program_count() == 3U);
    for (size_t i = 0U; i < 3U; ++i) {
        const DakSystemProgramInfo *program = dak_system_program_at(i);
        assert(program != NULL);
        assert(program->id == expected_ids[i]);
        assert(program->name != NULL && program->name[0] != '\0');
        assert(program->reaper_module != NULL && program->reaper_module[0] != '\0');
        assert(program->catalogue_records == expected_records[i]);
        assert(program->category_count == expected_category_counts[i]);
        total += program->catalogue_records;
    }
    assert(total == DAK_SYSTEM_PROGRAMS_CATALOGUE_COUNT);
    assert(dak_system_program_at(3U) == NULL);
    assert(dak_system_program_find(DAK_SYSTEM_PROGRAM_INVALID) == NULL);
    assert(dak_system_program_for_domain(DAK_SYSTEM_DOMAIN_PROCESS) == DAK_SYSTEM_PROGRAM_CORE);
    assert(dak_system_program_for_domain(DAK_SYSTEM_DOMAIN_FILESYSTEM) == DAK_SYSTEM_PROGRAM_STORAGE);
    assert(dak_system_program_for_domain(DAK_SYSTEM_DOMAIN_NETWORK) == DAK_SYSTEM_PROGRAM_NET);
    assert(dak_system_program_for_domain(DAK_SYSTEM_DOMAIN_CRYPTO) == DAK_SYSTEM_PROGRAM_NET);
    assert(dak_system_program_for_domain(DAK_SYSTEM_DOMAIN_INVALID) == DAK_SYSTEM_PROGRAM_INVALID);
}

static void test_all_twenty_catalogue_categories(void) {
    static const char *const core_categories[] = {
        "boot-recovery", "configuration-environment", "desktop-input",
        "developer-build", "hardware-device", "memory-management",
        "process-job-control", "resource-power", "service-ipc",
        "system-diagnostics", "system-management", "user-session",
        "virtualization-isolation"
    };
    static const char *const storage_categories[] = {
        "archive-compression", "backup-integrity", "package-management",
        "storage-filesystem", "text-data"
    };
    static const char *const net_categories[] = {
        "networking", "security-identity"
    };

    for (size_t i = 0U; i < sizeof(core_categories) / sizeof(core_categories[0]); ++i) {
        assert(dak_system_program_for_category(core_categories[i]) == DAK_SYSTEM_PROGRAM_CORE);
        assert(dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_CORE, core_categories[i]));
        assert(!dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_STORAGE, core_categories[i]));
        assert(!dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_NET, core_categories[i]));
    }
    for (size_t i = 0U; i < sizeof(storage_categories) / sizeof(storage_categories[0]); ++i) {
        assert(dak_system_program_for_category(storage_categories[i]) == DAK_SYSTEM_PROGRAM_STORAGE);
        assert(dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_STORAGE, storage_categories[i]));
        assert(!dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_CORE, storage_categories[i]));
    }
    for (size_t i = 0U; i < sizeof(net_categories) / sizeof(net_categories[0]); ++i) {
        assert(dak_system_program_for_category(net_categories[i]) == DAK_SYSTEM_PROGRAM_NET);
        assert(dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_NET, net_categories[i]));
        assert(!dak_system_program_owns_category(DAK_SYSTEM_PROGRAM_STORAGE, net_categories[i]));
    }
    assert(dak_system_program_for_category("unknown-domain") == DAK_SYSTEM_PROGRAM_INVALID);
    assert(dak_system_program_for_category("") == DAK_SYSTEM_PROGRAM_INVALID);
    assert(dak_system_program_for_category(NULL) == DAK_SYSTEM_PROGRAM_INVALID);
}

static void test_every_registered_operation_has_one_owner(void) {
    size_t operation_count = dak_system_operation_count();
    for (size_t i = 0U; i < operation_count; ++i) {
        const DakSystemOperationInfo *operation = dak_system_operation_at(i);
        assert(operation != NULL);
        DakSystemProgramId owner = dak_system_program_for_operation(operation->operation);
        assert(owner != DAK_SYSTEM_PROGRAM_INVALID);
        assert(dak_system_program_accepts(owner, operation->operation));
        for (size_t p = 1U; p <= 3U; ++p) {
            DakSystemProgramId candidate = (DakSystemProgramId)p;
            if (candidate != owner)
                assert(!dak_system_program_accepts(candidate, operation->operation));
        }
    }
    assert(dak_system_program_for_operation((DakSystemOperation)0x7fff) ==
           DAK_SYSTEM_PROGRAM_INVALID);
}

static void test_host_dispatch_and_capabilities(void) {
    MockHost mock = {0U, 0};
    DakSystemHost host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_PROCESS_INSPECT,
        &mock,
        mock_dispatch
    };
    DakSystemError error = {0};
    uint64_t result = 0U;
    size_t result_size = 99U;

    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_CORE, &host,
        DAK_SYSTEM_PROCESS_CURRENT_ID, NULL, 0U,
        &result, sizeof(result), &result_size, &error) == DAK_SYSTEM_OK);
    assert(mock.calls == 1U);
    assert(result_size == sizeof(result));
    assert(result == UINT64_C(4242));

    result_size = 99U;
    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_STORAGE, &host,
        DAK_SYSTEM_PROCESS_CURRENT_ID, NULL, 0U,
        &result, sizeof(result), &result_size, &error) == DAK_SYSTEM_DOMAIN_MISMATCH);
    assert(result_size == 0U);
    assert(mock.calls == 1U);

    host.granted_capabilities = 0U;
    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_CORE, &host,
        DAK_SYSTEM_PROCESS_CURRENT_ID, NULL, 0U,
        &result, sizeof(result), &result_size, &error) == DAK_SYSTEM_ACCESS_DENIED);
    assert(mock.calls == 1U);

    host.granted_capabilities = DAK_SYSTEM_CAP_PROCESS_INSPECT;
    mock.violate_output_size = 1;
    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_CORE, &host,
        DAK_SYSTEM_PROCESS_CURRENT_ID, NULL, 0U,
        &result, sizeof(result), &result_size, &error) == DAK_SYSTEM_HOST_CONTRACT_VIOLATION);
    assert(result_size == 0U);
    assert(mock.calls == 2U);
}

static void test_fail_closed_boundaries(void) {
    DakSystemHost host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_FS_HANDLE,
        NULL,
        NULL
    };
    DakSystemError error = {0};
    size_t output_size = 77U;
    uint8_t output[8] = {0};

    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_STORAGE, &host, DAK_SYSTEM_FS_OPEN,
        NULL, 0U, output, sizeof(output), &output_size, &error)
        == DAK_SYSTEM_ADAPTER_UNAVAILABLE);
    assert(output_size == 0U);

    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_CORE, &host, DAK_SYSTEM_FS_OPEN,
        NULL, 0U, output, sizeof(output), &output_size, &error)
        == DAK_SYSTEM_DOMAIN_MISMATCH);
    assert(output_size == 0U);

    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_INVALID, &host, DAK_SYSTEM_FS_OPEN,
        NULL, 0U, output, sizeof(output), &output_size, &error)
        == DAK_SYSTEM_INVALID_ARGUMENT);
    assert(output_size == 0U);

    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_STORAGE, &host, DAK_SYSTEM_FS_OPEN,
        NULL, 0U, output, sizeof(output), NULL, &error)
        == DAK_SYSTEM_INVALID_ARGUMENT);

    host.dispatch = mock_dispatch;
    assert(dak_system_program_invoke(
        DAK_SYSTEM_PROGRAM_STORAGE, &host, DAK_SYSTEM_FS_OPEN,
        output, DAK_SYSTEM_MAX_IO_BYTES + 1U,
        output, sizeof(output), &output_size, &error)
        == DAK_SYSTEM_IO_LIMIT);
}

int main(void) {
    test_three_program_registry();
    test_all_twenty_catalogue_categories();
    test_every_registered_operation_has_one_owner();
    test_host_dispatch_and_capabilities();
    test_fail_closed_boundaries();
    puts("Duck three-program Reaper routing contracts passed");
    return 0;
}
