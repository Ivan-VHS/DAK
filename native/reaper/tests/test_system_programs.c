#include "dak/reaper/system_programs.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t calls;
    DakSystemOperation last_operation;
    int oversized_result;
} MockHost;

static int mock_dispatch(void *context, DakSystemOperation operation,
                         const void *input, size_t input_size, void *output,
                         size_t output_capacity, size_t *output_size) {
    MockHost *mock = (MockHost *)context;
    static const uint8_t reply[] = {'o', 'k'};
    (void)input;
    (void)input_size;
    if (mock == NULL || output_size == NULL) return -1;
    mock->calls += 1U;
    mock->last_operation = operation;
    if (mock->oversized_result != 0) {
        *output_size = output_capacity + 1U;
        return 0;
    }
    if (output == NULL || output_capacity < sizeof(reply)) return -1;
    memcpy(output, reply, sizeof(reply));
    *output_size = sizeof(reply);
    return 0;
}

static DakSystemHost make_host(MockHost *mock, uint64_t capabilities) {
    DakSystemHost host = {0};
    host.abi_version = DAK_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.granted_capabilities = capabilities;
    host.context = mock;
    host.dispatch = mock_dispatch;
    return host;
}

static void test_catalogue(void) {
    assert(dak_system_program_count() == 563U);
    assert(dak_system_program_at(0U) != NULL);
    assert(strcmp(dak_system_program_at(0U)->id, "DUCK-SYS-0001") == 0);
    assert(strcmp(dak_system_program_at(562U)->id, "DUCK-SYS-0563") == 0);
    assert(dak_system_program_at(563U) == NULL);
    for (size_t i = 0U; i < dak_system_program_count(); ++i) {
        const DakSystemProgramInfo *left = dak_system_program_at(i);
        assert(left != NULL && left->command[0] != '\0');
        assert(dak_system_program_find(left->id) == left);
        assert(dak_system_program_find(left->command) == left);
        for (size_t j = i + 1U; j < dak_system_program_count(); ++j) {
            const DakSystemProgramInfo *right = dak_system_program_at(j);
            assert(strcmp(left->id, right->id) != 0);
            assert(strcmp(left->command, right->command) != 0);
        }
    }
    assert(dak_system_program_find("DUCK-SYS-9999") == NULL);
    assert(dak_system_program_find(NULL) == NULL);
}

static void test_plan_validation(void) {
    const DakSystemProgramInfo *program = NULL;
    DakSystemProgramError error = {0};
    const DakSystemProgramInfo *current = dak_system_program_find("process-current-id");
    assert(current != NULL);
    assert(dak_system_program_validate_plan(current->id, current->command, &program, &error)
           == DAK_SYSTEM_PROGRAM_OK);
    assert(program == current);
    assert(dak_system_program_validate_plan(current->id, "process-list", &program, &error)
           == DAK_SYSTEM_PROGRAM_PLAN_MISMATCH);
    assert(program == NULL);
    assert(dak_system_program_validate_plan("DUCK-SYS-9999", "process-list", &program, &error)
           == DAK_SYSTEM_PROGRAM_NOT_FOUND);
}

static void test_adapter_required_and_capability_gate(void) {
    MockHost mock = {0};
    DakSystemHost host = make_host(&mock, DAK_SYSTEM_CAP_PROCESS_INSPECT);
    DakSystemProgramError error = {0};
    uint8_t output[8] = {0};
    size_t output_size = 77U;
    const DakSystemProgramInfo *list = dak_system_program_find("process-list");
    assert(list != NULL);
    assert(dak_system_program_invoke(&host, list->id, list->command, NULL, 0U,
        output, sizeof(output), &output_size, 1, &error)
        == DAK_SYSTEM_PROGRAM_ADAPTER_REQUIRED);
    assert(output_size == 0U && mock.calls == 0U);

    const DakSystemProgramInfo *current = dak_system_program_find("process-current-id");
    assert(current != NULL);
    assert(dak_system_program_invoke(&host, current->id, current->command, NULL, 0U,
        output, sizeof(output), &output_size, 0, &error) == DAK_SYSTEM_PROGRAM_OK);
    assert(output_size == 2U && output[0] == 'o' && output[1] == 'k');
    assert(mock.calls == 1U && mock.last_operation == DAK_SYSTEM_PROCESS_CURRENT_ID);

    host.granted_capabilities = 0U;
    output_size = 99U;
    assert(dak_system_program_invoke(&host, current->id, current->command, NULL, 0U,
        output, sizeof(output), &output_size, 0, &error)
        == DAK_SYSTEM_PROGRAM_HOST_REJECTED);
    assert(output_size == 0U && error.host_status == DAK_SYSTEM_ACCESS_DENIED);
    assert(mock.calls == 1U);
}

static void test_confirmation_and_write_route(void) {
    MockHost mock = {0};
    DakSystemHost host = make_host(&mock, DAK_SYSTEM_CAP_FS_WRITE);
    DakSystemProgramError error = {0};
    const DakSystemProgramInfo *write_program = dak_system_program_find("fs-write");
    static const uint8_t input[] = {0x41U};
    uint8_t output[8] = {0};
    size_t output_size = 50U;
    assert(write_program != NULL);
    assert(write_program->requires_confirmation == 1U);
    assert(dak_system_program_invoke(&host, write_program->id, write_program->command,
        input, sizeof(input), output, sizeof(output), &output_size, 0, &error)
        == DAK_SYSTEM_PROGRAM_CONFIRMATION_REQUIRED);
    assert(output_size == 0U && mock.calls == 0U);
    assert(dak_system_program_invoke(&host, write_program->id, write_program->command,
        input, sizeof(input), output, sizeof(output), &output_size, 1, &error)
        == DAK_SYSTEM_PROGRAM_OK);
    assert(output_size == 2U && mock.last_operation == DAK_SYSTEM_FS_WRITE);
    assert(mock.calls == 1U);
}

static void test_bounds_and_host_contract(void) {
    MockHost mock = {0};
    DakSystemHost host = make_host(&mock, DAK_SYSTEM_CAP_PROCESS_INSPECT);
    DakSystemProgramError error = {0};
    const DakSystemProgramInfo *current = dak_system_program_find("process-current-id");
    uint8_t output[4] = {0};
    size_t output_size = 42U;
    uint8_t *large = (uint8_t *)calloc((size_t)DAK_SYSTEM_MAX_IO_BYTES + 1U, 1U);
    assert(current != NULL && large != NULL);
    assert(dak_system_program_invoke(&host, current->id, current->command, large,
        (size_t)DAK_SYSTEM_MAX_IO_BYTES + 1U, output, sizeof(output), &output_size,
        0, &error) == DAK_SYSTEM_PROGRAM_BUFFER_LIMIT);
    assert(output_size == 0U && mock.calls == 0U);
    free(large);

    mock.oversized_result = 1;
    assert(dak_system_program_invoke(&host, current->id, current->command, NULL, 0U,
        output, sizeof(output), &output_size, 0, &error)
        == DAK_SYSTEM_PROGRAM_HOST_REJECTED);
    assert(output_size == 0U && error.host_status == DAK_SYSTEM_HOST_CONTRACT_VIOLATION);
}

static void test_invalid_arguments(void) {
    MockHost mock = {0};
    DakSystemHost host = make_host(&mock, DAK_SYSTEM_CAP_PROCESS_INSPECT);
    DakSystemProgramError error = {0};
    size_t output_size = 12U;
    assert(dak_system_program_invoke(&host, "DUCK-SYS-0002", "process-current-id",
        NULL, 0U, NULL, 0U, NULL, 0, &error) == DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT);
    assert(dak_system_program_invoke(&host, "DUCK-SYS-0002", "process-current-id",
        NULL, 0U, NULL, 0U, &output_size, 2, &error) == DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT);
    assert(output_size == 0U);
}

int main(void) {
    test_catalogue();
    test_plan_validation();
    test_adapter_required_and_capability_gate();
    test_confirmation_and_write_route();
    test_bounds_and_host_contract();
    test_invalid_arguments();
    puts("Duck 563 system-program catalogue and SystemHost bridge tests passed");
    return 0;
}
