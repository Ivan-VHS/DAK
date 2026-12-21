#include "cpu_model.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

int main(void) {
    size_t required_words = 99U;

    assert(dak_cpu_feature_bitmap_required_words(0U, &required_words) == 1);
    assert(required_words == 0U);
    assert(dak_cpu_feature_bitmap_required_words(65U, &required_words) == 1);
    assert(required_words == 2U);
    assert(dak_cpu_feature_bitmap_required_words(129U, &required_words) == 1);
    assert(required_words == 3U);
    assert(dak_cpu_feature_bitmap_required_words(1U, NULL) == 0);

    uint64_t storage[64];
    dak_cpu_feature_bitmap features = {0};
    assert(dak_cpu_feature_bitmap_bind(&features, storage, 64U) == 1);

    assert(dak_cpu_feature_bitmap_test(&features, 0U) == 0);
    assert(dak_cpu_feature_bitmap_set(&features, 0U) == 1);
    assert(dak_cpu_feature_bitmap_set(&features, 63U) == 1);
    assert(dak_cpu_feature_bitmap_set(&features, 64U) == 1);
    assert(dak_cpu_feature_bitmap_set(&features, 4095U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 0U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 63U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 64U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 4095U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 4096U) == -1);
    assert(dak_cpu_feature_bitmap_clear(&features, 64U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 64U) == 0);
    assert(dak_cpu_feature_bitmap_clear_all(&features) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 4095U) == 0);

    assert(dak_cpu_feature_bitmap_bind(&features, NULL, 0U) == 1);
    assert(dak_cpu_feature_bitmap_test(&features, 0U) == -1);
    assert(dak_cpu_feature_bitmap_bind(&features, NULL, 1U) == 0);
    assert(dak_cpu_feature_bitmap_bind(&features, storage, 0U) == 0);
    assert(dak_cpu_feature_bitmap_bind(NULL, NULL, 0U) == 0);

    dak_cpu_descriptor descriptor = {0};
    descriptor.architecture = DAK_CPU_ARCH_AARCH64;
    descriptor.byte_order = DAK_CPU_BYTE_ORDER_LITTLE;
    descriptor.register_bits = 64U;
    descriptor.topology.logical_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    descriptor.topology.package_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    descriptor.topology.die_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    descriptor.topology.cluster_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    descriptor.topology.core_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    descriptor.topology.thread_id = DAK_CPU_TOPOLOGY_UNKNOWN_ID;
    assert(dak_cpu_descriptor_validate(&descriptor) == 1);

    descriptor.architecture = DAK_CPU_ARCH_UNKNOWN;
    assert(dak_cpu_descriptor_validate(&descriptor) == 0);
    descriptor.architecture = DAK_CPU_ARCH_RISCV64;
    descriptor.byte_order = DAK_CPU_BYTE_ORDER_UNKNOWN;
    assert(dak_cpu_descriptor_validate(&descriptor) == 0);
    descriptor.byte_order = DAK_CPU_BYTE_ORDER_BIG;
    descriptor.register_bits = 0U;
    assert(dak_cpu_descriptor_validate(&descriptor) == 0);
    descriptor.register_bits = 64U;
    descriptor.base_frequency_hz = UINT64_C(2000000000);
    descriptor.maximum_frequency_hz = UINT64_C(1500000000);
    assert(dak_cpu_descriptor_validate(&descriptor) == 0);
    descriptor.maximum_frequency_hz = UINT64_C(3000000000);
    assert(dak_cpu_descriptor_validate(&descriptor) == 1);

    return 0;
}
