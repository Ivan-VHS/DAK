#include "platform_arch.h"

#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

static int test_architecture_profiles(void) {
    dak_arch_profile profile;
    CHECK(dak_arch_profile_query(DAK_ARCH_X86_64, &profile) == 1);
    CHECK(profile.status == DAK_ARCH_PROFILE_NATIVE_PARTIAL);
    CHECK((profile.implemented_features & DAK_ARCH_FEATURE_PCIE_ECAM) != 0u);
    CHECK((profile.implemented_features & DAK_ARCH_FEATURE_IOMMU_DMA) == 0u);

    CHECK(dak_arch_profile_query(DAK_ARCH_ARM64, &profile) == 1);
    CHECK(profile.status == DAK_ARCH_PROFILE_CONTRACT_ONLY);
    CHECK(profile.implemented_features == 0u);
    CHECK((profile.contract_features & DAK_ARCH_FEATURE_DEVICE_TREE) != 0u);

    CHECK(dak_arch_profile_query(DAK_ARCH_ELBRUS_E2K, &profile) == 1);
    CHECK(profile.status == DAK_ARCH_PROFILE_CONTRACT_ONLY);
    CHECK(profile.implemented_features == 0u);

    CHECK(dak_arch_profile_query(DAK_ARCH_UNKNOWN, &profile) == 0);
    return 1;
}
int main(void) {
    if (!test_architecture_profiles()) return 1;
    puts("DAK architecture profile tests passed");
    return 0;
}
