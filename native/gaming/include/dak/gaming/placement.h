#ifndef DAK_GAMING_PLACEMENT_H
#define DAK_GAMING_PLACEMENT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Mirrors the bounded dak.hardware-topology.v1 record contract. */
#define DAK_GAMING_MAX_TOPOLOGY_CPUS 1024U
#define DAK_GAMING_PROVIDER_ID_MAX 128U

typedef enum {
    DAK_GAMING_OK = 0,
    DAK_GAMING_DEGRADED,
    DAK_GAMING_INVALID_ARGUMENT,
    DAK_GAMING_INVALID_TOPOLOGY,
    DAK_GAMING_DUPLICATE_CPU,
    DAK_GAMING_OUTPUT_TOO_SMALL,
    DAK_GAMING_INVALID_ENERGY_WINDOW
} DakGamingStatus;

typedef enum {
    DAK_GAMING_CPU_STANDARD = 0,
    DAK_GAMING_CPU_PERFORMANCE,
    DAK_GAMING_CPU_EFFICIENCY
} DakGamingCpuClass;

typedef enum {
    DAK_GAMING_TOPOLOGY_READ_ONLY = 0,
    DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED
} DakGamingTopologyAuthority;

typedef struct {
    uint32_t logical_id;
    uint32_t core_id;
    uint32_t capacity;
    DakGamingCpuClass cpu_class;
    uint8_t online;
} DakGamingCpuRecord;

typedef struct {
    uint64_t generation;
    DakGamingTopologyAuthority authority;
    const DakGamingCpuRecord *cpus;
    size_t cpu_count;
} DakGamingTopology;

typedef struct {
    uint64_t *words;
    size_t word_count;
} DakGamingCpuMask;

typedef struct {
    DakGamingCpuMask online;
    DakGamingCpuMask critical;
    DakGamingCpuMask background;
    size_t required_word_count;
    size_t online_cpu_count;
    size_t critical_cpu_count;
    size_t background_cpu_count;
    uint8_t can_apply_native_request;
    uint8_t degraded;
} DakGamingPlacement;

/*
 * Builds a provider-side placement candidate without allocating memory or
 * touching hardware. The caller supplies all output bitsets. Logical CPU IDs
 * are sparse uint32_t values; masks grow to the highest observed ID instead
 * of silently truncating at 64 CPUs.
 *
 * Critical work prefers verified performance CPUs. Background work prefers
 * efficiency and standard CPUs. Missing partitions degrade to shared online
 * masks. Read-only topology never authorizes native application.
 */
DakGamingStatus dak_gaming_placement_build(
    const DakGamingTopology *topology,
    int prefer_performance_cores,
    DakGamingPlacement *placement
);

typedef struct {
    const char *provider_id;
    uint64_t start_monotonic_ns;
    uint64_t end_monotonic_ns;
    uint64_t energy_microjoules;
    uint64_t presented_frames;
    uint8_t valid;
} DakGamingEnergyWindow;

typedef struct {
    double frames_per_joule;
    double joules_per_frame;
} DakGamingEfficiency;

/*
 * Calculates measured efficiency only. It does not synthesize missing power
 * readings or assert that two benchmark windows have equivalent quality.
 */
DakGamingStatus dak_gaming_efficiency_calculate(
    const DakGamingEnergyWindow *window,
    DakGamingEfficiency *efficiency
);

DakGamingStatus dak_gaming_efficiency_ratio(
    const DakGamingEfficiency *candidate,
    const DakGamingEfficiency *baseline,
    double *ratio
);

const char *dak_gaming_status_name(DakGamingStatus status);

#ifdef __cplusplus
}
#endif

#endif
