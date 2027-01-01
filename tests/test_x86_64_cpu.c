#include "cpu.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    duckos_x86_64_cpu_info info;
    assert(duckos_x86_64_cpu_probe(&info));
    assert(info.vendor[0] != '\0');
    assert(info.max_basic_leaf >= 1U);
    assert(info.logical_processors_per_package >= 1U);
    assert(info.physical_cores_per_package >= 1U);
    assert(info.smt_threads_per_core >= 1U);
    const uint32_t known_features = (UINT32_C(1) << 15) - 1U;
    assert((info.features & ~known_features) == 0U);

    uint64_t shared_feature_words[2] = {0U, 0U};
    dak_cpu_descriptor descriptor;
    assert(dak_x86_64_cpu_probe_descriptor(
        &descriptor, shared_feature_words, 2U
    ) == 1);
    assert(descriptor.architecture == DAK_CPU_ARCH_X86_64);
    assert(descriptor.byte_order == DAK_CPU_BYTE_ORDER_LITTLE);
    assert(descriptor.register_bits == 64U);
    assert(descriptor.vendor[0] != '\0');
    assert(descriptor.topology.logical_id != DAK_CPU_TOPOLOGY_UNKNOWN_ID);
    assert(dak_cpu_feature_bitmap_test(
        &descriptor.features, DAK_CPU_FEATURE_X86_SSE2
    ) == 1);
    assert(dak_cpu_descriptor_validate(&descriptor) == 1);
    assert(dak_x86_64_cpu_probe_descriptor(
        &descriptor, shared_feature_words, 1U
    ) == 0);
    printf("x86_64 CPU probe: %.12s family=%u model=%u stepping=%u logical=%u cores=%u features=0x%x\n",
           info.vendor, info.family, info.model, info.stepping,
           info.logical_processors_per_package,
           info.physical_cores_per_package, info.features);
    return 0;
}
