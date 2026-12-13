#include "dak/vm/config.h"

#include <stdio.h>
#include <string.h>

static int expect_result(const char *label, dak_vm_config_v1 config,
                         dak_vm_validation_result_v1 expected)
{
    const dak_vm_validation_result_v1 actual = dak_vm_validate_config_v1(&config);
    if (actual != expected) {
        fprintf(stderr, "%s: expected %d, received %d\n", label, (int)expected, (int)actual);
        return 1;
    }
    return 0;
}

int main(void)
{
    dak_vm_config_v1 config;
    int failures = 0;

    (void)memset(&config, 0, sizeof(config));
    config.struct_size = (uint32_t)sizeof(config);
    config.version = DAK_VM_CONFIG_VERSION_V1;
    config.kind = DAK_VM_KIND_DESKTOP;
    config.architecture = DAK_VM_ARCH_X86_64;
    config.memory_mb = UINT32_C(4096);
    config.cpus = UINT32_C(4);
    config.disk_bytes = UINT64_C(68719476736);
    failures += expect_result("valid desktop profile", config, DAK_VM_VALID);

    config.kind = DAK_VM_KIND_ANDROID_IMAGE;
    config.memory_mb = DAK_VM_ANDROID_MEMORY_MIN_MB;
    failures += expect_result("valid Android image profile", config, DAK_VM_VALID);
    config.memory_mb = DAK_VM_MEMORY_MIN_MB;
    failures += expect_result("Android memory floor", config, DAK_VM_INVALID_MEMORY);

    config.kind = DAK_VM_KIND_DESKTOP;
    config.memory_mb = DAK_VM_MEMORY_MAX_MB + UINT32_C(1);
    failures += expect_result("memory upper bound", config, DAK_VM_INVALID_MEMORY);
    config.memory_mb = UINT32_C(4096);
    config.cpus = UINT32_C(0);
    failures += expect_result("CPU lower bound", config, DAK_VM_INVALID_CPU_COUNT);
    config.cpus = DAK_VM_CPU_MAX + UINT32_C(1);
    failures += expect_result("CPU upper bound", config, DAK_VM_INVALID_CPU_COUNT);
    config.cpus = UINT32_C(4);
    config.disk_bytes = DAK_VM_DISK_MIN_BYTES - UINT64_C(1);
    failures += expect_result("disk lower bound", config, DAK_VM_INVALID_DISK_SIZE);
    config.disk_bytes = DAK_VM_DISK_MAX_BYTES + UINT64_C(1);
    failures += expect_result("disk upper bound", config, DAK_VM_INVALID_DISK_SIZE);
    config.disk_bytes = UINT64_C(68719476736);
    config.network_enabled = UINT32_C(2);
    failures += expect_result("network flag", config, DAK_VM_INVALID_NETWORK_FLAG);
    config.network_enabled = UINT32_C(0);
    config.reserved = UINT32_C(1);
    failures += expect_result("reserved field", config, DAK_VM_INVALID_RESERVED);
    config.reserved = UINT32_C(0);
    config.version = UINT32_C(99);
    failures += expect_result("version mismatch", config, DAK_VM_INVALID_VERSION);
    config.version = DAK_VM_CONFIG_VERSION_V1;
    config.struct_size -= UINT32_C(1);
    failures += expect_result("structure size mismatch", config, DAK_VM_INVALID_SIZE);
    failures += (dak_vm_validate_config_v1(NULL) != DAK_VM_INVALID_NULL) ? 1 : 0;

    if (failures != 0) {
        fprintf(stderr, "DAK VM config tests failed: %d\n", failures);
        return 1;
    }
    puts("DAK VM configuration contracts passed.");
    return 0;
}
