#ifndef DAK_POWER_RUNTIME_H
#define DAK_POWER_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#include "dak/processor_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PROCESSOR_POWER_MAX_ADAPTERS 8U
#define DAK_PROCESSOR_POWER_RUNTIME_MAGIC UINT32_C(0x44504f57)

enum {
    DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY = UINT32_C(0x00010001),
    DAK_POWER_ADAPTER_ID_X86_64_THERMAL = UINT32_C(0x00010002)
};

enum {
    DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR = UINT32_C(1) << 0,
    DAK_POWER_FEATURE_TURBO_BOOST = UINT32_C(1) << 1,
    DAK_POWER_FEATURE_HWP = UINT32_C(1) << 2,
    DAK_POWER_FEATURE_HWP_NOTIFICATION = UINT32_C(1) << 3,
    DAK_POWER_FEATURE_HWP_ACTIVITY_WINDOW = UINT32_C(1) << 4,
    DAK_POWER_FEATURE_HWP_ENERGY_PREFERENCE = UINT32_C(1) << 5,
    DAK_POWER_FEATURE_HWP_PACKAGE_REQUEST = UINT32_C(1) << 6,
    DAK_POWER_FEATURE_AMD_HARDWARE_PSTATE = UINT32_C(1) << 7,
    DAK_POWER_FEATURE_AMD_HARDWARE_THERMAL = UINT32_C(1) << 8,
    DAK_POWER_FEATURE_AMD_SOFTWARE_THERMAL = UINT32_C(1) << 9,
    DAK_POWER_FEATURE_PACKAGE_THERMAL_MANAGEMENT = UINT32_C(1) << 10,
    DAK_POWER_FEATURE_AMD_CORE_PERFORMANCE_BOOST = UINT32_C(1) << 11,
    DAK_POWER_FEATURE_THERMAL_TRIP = UINT32_C(1) << 12
};

typedef enum {
    DAK_POWER_ADAPTER_FREQUENCY = 1,
    DAK_POWER_ADAPTER_THERMAL = 2
} DakProcessorPowerAdapterKind;

typedef enum {
    /* Hardware was observed, but no write-capable driver was qualified. */
    DAK_POWER_ADAPTER_DISCOVERED = 1,
    /* A driver supplied validated operations and an explicit power capability. */
    DAK_POWER_ADAPTER_QUALIFIED = 2
} DakProcessorPowerAdapterState;

typedef struct {
    uint32_t adapter_id;
    DakProcessorPowerAdapterKind kind;
    DakProcessorPowerAdapterState state;
    uint32_t hardware_features;
    uint32_t minimum_khz;
    uint32_t target_khz;
    uint32_t maximum_khz;
    DakProcessorPlatformOps platform;
} DakProcessorPowerAdapter;

typedef struct {
    uint32_t magic;
    uint32_t logical_cpu_count;
    uint32_t topology_generation;
    uint32_t automatic_apply_enabled;
    DakProcessorPowerProfile active_profile;
    size_t adapter_count;
    uint32_t frequency_apply_count;
    uint32_t thermal_apply_count;
    DakProcessorPowerAdapter adapters[DAK_PROCESSOR_POWER_MAX_ADAPTERS];
} DakProcessorPowerRuntime;

DakProcessorStatus dak_processor_power_runtime_init(
    DakProcessorPowerRuntime *runtime,
    uint32_t logical_cpu_count,
    uint32_t topology_generation
);

/* Discovery registers a read-only adapter record, never a hardware writer. */
DakProcessorStatus dak_processor_power_register_discovered(
    DakProcessorPowerRuntime *runtime,
    uint32_t adapter_id,
    DakProcessorPowerAdapterKind kind,
    uint32_t hardware_features
);

/* A discovered record can be promoted only by a qualified platform driver. */
DakProcessorStatus dak_processor_power_register_qualified(
    DakProcessorPowerRuntime *runtime,
    const DakProcessorPowerAdapter *adapter
);

DakProcessorStatus dak_processor_power_set_automatic(
    DakProcessorPowerRuntime *runtime,
    int enabled
);

DakProcessorStatus dak_processor_power_set_profile(
    DakProcessorPowerRuntime *runtime,
    DakProcessorPowerProfile profile
);

/* Applies only qualified callbacks; unknown hardware is always skipped. */
DakProcessorStatus dak_processor_power_apply(
    DakProcessorPowerRuntime *runtime
);

#ifdef __cplusplus
}
#endif

#endif
