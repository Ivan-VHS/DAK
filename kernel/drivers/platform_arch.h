#ifndef DAK_KERNEL_PLATFORM_ARCH_H
#define DAK_KERNEL_PLATFORM_ARCH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_architecture {
    DAK_ARCH_UNKNOWN = 0,
    DAK_ARCH_X86_64 = 1,
    DAK_ARCH_ARM64 = 2,
    DAK_ARCH_ELBRUS_E2K = 3
} dak_architecture;

typedef enum dak_arch_profile_status {
    DAK_ARCH_PROFILE_UNKNOWN = 0,
    DAK_ARCH_PROFILE_NATIVE_PARTIAL = 1,
    DAK_ARCH_PROFILE_CONTRACT_ONLY = 2
} dak_arch_profile_status;

enum {
    DAK_ARCH_FEATURE_LEGACY_PCI_CONFIG = UINT64_C(1) << 0,
    DAK_ARCH_FEATURE_PCIE_ECAM = UINT64_C(1) << 1,
    DAK_ARCH_FEATURE_OWNED_PAGE_TABLES = UINT64_C(1) << 2,
    DAK_ARCH_FEATURE_CPU_EXCEPTION_TABLE = UINT64_C(1) << 3,
    DAK_ARCH_FEATURE_EXTERNAL_IRQ_ROUTING = UINT64_C(1) << 4,
    DAK_ARCH_FEATURE_IOMMU_DMA = UINT64_C(1) << 5,
    DAK_ARCH_FEATURE_XHCI_STARTUP = UINT64_C(1) << 6,
    DAK_ARCH_FEATURE_DEVICE_TREE = UINT64_C(1) << 7,
    DAK_ARCH_FEATURE_MMIO_LEASES = UINT64_C(1) << 8
};

typedef struct dak_arch_profile {
    dak_architecture architecture;
    dak_arch_profile_status status;
    const char *name;
    uint64_t implemented_features;
    uint64_t contract_features;
} dak_arch_profile;

/* Returns a descriptive profile; contract features are not native backends. */
int dak_arch_profile_query(dak_architecture architecture,
                           dak_arch_profile *profile);
dak_architecture dak_architecture_current(void);

#ifdef __cplusplus
}
#endif

#endif
