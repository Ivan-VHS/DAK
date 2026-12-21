#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/dabi64.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t release_count = 0u;

static void *host_allocate(void *context, uint64_t size, uint64_t alignment) {
    (void)context;
    (void)alignment;
    return malloc((size_t)size);
}

static void host_release(void *context, void *allocation) {
    (void)context;
    if (allocation != NULL) ++release_count;
    free(allocation);
}

static void host_log(void *context, uint32_t level, const char *message, uint64_t length) {
    (void)context; (void)level; (void)message; (void)length;
}

static DakDabi64Status sum_i64(
    const DakDabi64HostV1 *host,
    const DakDabi64Value *arguments,
    uint64_t argument_count,
    DakDabi64Value *result
) {
    (void)host;
    if (argument_count != 2u) return DAK_DABI64_ARITY_ERROR;
    if (arguments[0].kind != DAK_DABI64_VALUE_I64 ||
        arguments[1].kind != DAK_DABI64_VALUE_I64)
        return DAK_DABI64_INVALID_VALUE;
    int64_t left = 0, right = 0;
    memcpy(&left, &arguments[0].payload, sizeof left);
    memcpy(&right, &arguments[1].payload, sizeof right);
    int64_t sum = left + right;
    result->kind = DAK_DABI64_VALUE_I64;
    memcpy(&result->payload, &sum, sizeof sum);
    return DAK_DABI64_OK;
}

static const DakDabi64ModuleV1 sample_module = {
    DAK_DABI64_ABI_VERSION, sizeof(DakDabi64ModuleV1),
    "sample.sum", 0u, 0u, NULL, sum_i64, NULL
};

static void test_version_and_layout(void) {
    assert(sizeof(DakDabi64Value) == 24u);
    assert(dak_dabi64_abi_version() == DAK_DABI64_ABI_VERSION);
    assert(dak_dabi64_validate_module(&sample_module) == DAK_DABI64_OK);
    DakDabi64ModuleV1 wrong = sample_module;
    wrong.abi_version = 9u;
    assert(dak_dabi64_validate_module(&wrong) == DAK_DABI64_ABI_MISMATCH);
}

static void test_call_contract(void) {
    const DakDabi64HostV1 host = {
        DAK_DABI64_ABI_VERSION, sizeof(DakDabi64HostV1),
        NULL, host_allocate, host_release, host_log
    };
    DakDabi64Value arguments[2] = {
        {DAK_DABI64_VALUE_I64, 0u, 19u, 0u},
        {DAK_DABI64_VALUE_I64, 0u, 23u, 0u}
    };
    DakDabi64Value result = {0};
    assert(dak_dabi64_validate_host(&host) == DAK_DABI64_OK);
    assert(dak_dabi64_invoke(&host, &sample_module, arguments, 2u, &result) == DAK_DABI64_OK);
    assert(result.kind == DAK_DABI64_VALUE_I64 && result.payload == 42u);
    assert(dak_dabi64_invoke(&host, &sample_module, arguments, 1u, &result) == DAK_DABI64_ARITY_ERROR);
    const DakDabi64HostV1 wrong_host = {
        2u, sizeof(DakDabi64HostV1), NULL, host_allocate, host_release, host_log
    };
    assert(dak_dabi64_invoke(&wrong_host, &sample_module, arguments, 2u, &result) == DAK_DABI64_ABI_MISMATCH);
}

static void test_owned_value_release(void) {
    const DakDabi64HostV1 host = {
        DAK_DABI64_ABI_VERSION, sizeof(DakDabi64HostV1),
        NULL, host_allocate, host_release, host_log
    };
    char *memory = (char *)host_allocate(NULL, 8u, 8u);
    assert(memory != NULL);
    DakDabi64Value value = {
        DAK_DABI64_VALUE_UTF8, DAK_DABI64_VALUE_OWNED,
        (uint64_t)(uintptr_t)memory, 7u
    };
    dak_dabi64_value_release(&host, &value);
    assert(release_count == 1u);
    assert(value.kind == DAK_DABI64_VALUE_UNIT && value.payload == 0u);
}

static void test_rejects_invalid_values(void) {
    DakDabi64Value value = {DAK_DABI64_VALUE_BOOL, 0u, 2u, 0u};
    assert(dak_dabi64_validate_value(&value) == DAK_DABI64_INVALID_VALUE);
    value.kind = DAK_DABI64_VALUE_UTF8;
    value.payload = 0u;
    value.length = 4u;
    assert(dak_dabi64_validate_value(&value) == DAK_DABI64_INVALID_VALUE);

    static const uint8_t valid_text[] = {0x52u, 0xd0u, 0xb5u, 0xd0u, 0xb0u, 0xd0u, 0xb5u};
    value.payload = (uint64_t)(uintptr_t)valid_text;
    value.length = sizeof valid_text;
    assert(dak_dabi64_validate_value(&value) == DAK_DABI64_OK);

    static const uint8_t overlong_utf8[] = {0xc0u, 0xafu};
    value.payload = (uint64_t)(uintptr_t)overlong_utf8;
    value.length = sizeof overlong_utf8;
    assert(dak_dabi64_validate_value(&value) == DAK_DABI64_INVALID_VALUE);

    static const uint8_t surrogate_utf8[] = {0xedu, 0xa0u, 0x80u};
    value.payload = (uint64_t)(uintptr_t)surrogate_utf8;
    value.length = sizeof surrogate_utf8;
    assert(dak_dabi64_validate_value(&value) == DAK_DABI64_INVALID_VALUE);
}

int main(void) {
    test_version_and_layout();
    test_call_contract();
    test_owned_value_release();
    test_rejects_invalid_values();
    puts("DABI64 ABI tests passed");
    return 0;
}
