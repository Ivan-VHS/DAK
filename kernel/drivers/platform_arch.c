#include "platform_arch.h"

int dak_arch_profile_query(
    dak_architecture architecture,
    dak_arch_profile *profile
) {
    if (profile == NULL) return 0;
    profile->architecture = architecture;
    profile->implemented_features = 0u;
    profile->contract_features =
        DAK_ARCH_FEATURE_PCIE_ECAM |
        DAK_ARCH_FEATURE_EXTERNAL_IRQ_ROUTING |
        DAK_ARCH_FEATURE_IOMMU_DMA |
        DAK_ARCH_FEATURE_XHCI_STARTUP |
        DAK_ARCH_FEATURE_DEVICE_TREE |
        DAK_ARCH_FEATURE_MMIO_LEASES;

    switch (architecture) {
        case DAK_ARCH_X86_64:
            profile->status = DAK_ARCH_PROFILE_NATIVE_PARTIAL;
            profile->name = "x86_64";
            profile->implemented_features =
                DAK_ARCH_FEATURE_LEGACY_PCI_CONFIG |
                DAK_ARCH_FEATURE_PCIE_ECAM |
                DAK_ARCH_FEATURE_OWNED_PAGE_TABLES |
                DAK_ARCH_FEATURE_CPU_EXCEPTION_TABLE;
            return 1;
        case DAK_ARCH_ARM64:
            profile->status = DAK_ARCH_PROFILE_CONTRACT_ONLY;
            profile->name = "aarch64";
            return 1;
        case DAK_ARCH_ELBRUS_E2K:
            profile->status = DAK_ARCH_PROFILE_CONTRACT_ONLY;
            profile->name = "elbrus-e2k";
            return 1;
        default:
            profile->architecture = DAK_ARCH_UNKNOWN;
            profile->status = DAK_ARCH_PROFILE_UNKNOWN;
            profile->name = "unknown";
            profile->implemented_features = 0u;
            profile->contract_features = 0u;
            return 0;
    }
}

dak_architecture dak_architecture_current(void) {
#if defined(__x86_64__) || defined(_M_X64)
    return DAK_ARCH_X86_64;
#elif defined(__aarch64__) || defined(_M_ARM64)
    return DAK_ARCH_ARM64;
#elif defined(__e2k__) || defined(__elbrus__)
    return DAK_ARCH_ELBRUS_E2K;
#else
    return DAK_ARCH_UNKNOWN;
#endif
}
