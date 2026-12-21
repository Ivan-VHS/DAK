#ifndef DAK_PROCESSOR_CONTROL_H
#define DAK_PROCESSOR_CONTROL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PROCESSOR_MAX_LOGICAL_CPUS 64U
#define DAK_PROCESSOR_DIGEST_BYTES 32U
#define DAK_PROCESSOR_MAX_PATCH_BYTES (16U * 1024U * 1024U)
#define DAK_PROCESSOR_MAX_DEBUG_BYTES (64U * 1024U)

enum {
    DAK_PROCESSOR_CAP_POWER_CONTROL = UINT32_C(1) << 0,
    DAK_PROCESSOR_CAP_DEBUG_CAPTURE = UINT32_C(1) << 1,
    DAK_PROCESSOR_CAP_PATCH_STAGE = UINT32_C(1) << 2,
    DAK_PROCESSOR_CAP_PATCH_ACTIVATE = UINT32_C(1) << 3,
    DAK_PROCESSOR_CAP_PATCH_ROLLBACK = UINT32_C(1) << 4
};

typedef enum {
    DAK_PROCESSOR_OK = 0,
    DAK_PROCESSOR_INVALID_ARGUMENT,
    DAK_PROCESSOR_INVALID_TOPOLOGY,
    DAK_PROCESSOR_DUPLICATE_CPU,
    DAK_PROCESSOR_STALE_GENERATION,
    DAK_PROCESSOR_INVALID_STATE,
    DAK_PROCESSOR_NOT_QUIESCENT,
    DAK_PROCESSOR_ACCESS_DENIED,
    DAK_PROCESSOR_INCOMPATIBLE_ABI,
    DAK_PROCESSOR_INVALID_EVIDENCE,
    DAK_PROCESSOR_UNSUPPORTED,
    DAK_PROCESSOR_ADAPTER_FAILURE,
    DAK_PROCESSOR_OUTPUT_TOO_LARGE
} DakProcessorStatus;

typedef enum {
    REAPER_CPU_OFFLINE = 0,
    REAPER_CPU_STARTING,
    REAPER_CPU_ONLINE,
    REAPER_CPU_DRAINING,
    REAPER_CPU_QUARANTINED,
    REAPER_CPU_FAILED
} ReaperCpuState;

typedef enum {
    REAPER_THREAD_CREATED = 0,
    REAPER_THREAD_READY,
    REAPER_THREAD_RUNNING,
    REAPER_THREAD_BLOCKED,
    REAPER_THREAD_SLEEPING,
    REAPER_THREAD_ZOMBIE
} ReaperThreadState;

typedef enum {
    REAPER_REVISION_DRAFT = 0,
    REAPER_REVISION_VERIFIED,
    REAPER_REVISION_STAGED,
    REAPER_REVISION_ACTIVE,
    REAPER_REVISION_RETIRED,
    REAPER_REVISION_REJECTED
} ReaperRevisionState;

typedef struct {
    uint32_t logical_id;
    uint32_t core_id;
    uint32_t package_id;
    uint32_t generation;
    ReaperCpuState state;
} ReaperLogicalCpu;

typedef struct {
    uint64_t thread_id;
    uint64_t deadline_ns;
    uint64_t affinity_mask;
    uint64_t quantum_remaining;
    int32_t priority;
    uint32_t last_cpu;
    ReaperThreadState state;
} DakProcessorThread;

typedef struct {
    uint32_t logical_cpu_count;
    uint32_t online_cpu_count;
    uint32_t generation;
} DakProcessorTopology;

typedef struct {
    uint32_t abi_major;
    uint64_t generation;
    ReaperRevisionState state;
    uint8_t source_digest[DAK_PROCESSOR_DIGEST_BYTES];
} DakProcessorRevision;

typedef struct {
    uint32_t tests_total;
    uint32_t tests_passed;
    uint32_t tests_failed;
    uint32_t coverage_basis_points;
    uint8_t artifact_digest[DAK_PROCESSOR_DIGEST_BYTES];
} DakProcessorEvidence;

typedef struct {
    uint32_t cpu_id;
    uint32_t timeout_ms;
    uint32_t capture_limit;
    uint32_t capabilities;
    uint8_t trace_enabled;
    uint8_t single_step_enabled;
} DakProcessorDebugSession;

typedef struct {
    uint64_t token;
    uint64_t generation;
    uint32_t abi_major;
    uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES];
} DakProcessorPatchTicket;

typedef enum {
    DAK_PROCESSOR_POWER_BALANCED = 0,
    DAK_PROCESSOR_POWER_PERFORMANCE,
    DAK_PROCESSOR_POWER_EFFICIENCY,
    DAK_PROCESSOR_POWER_QUIET,
    DAK_PROCESSOR_POWER_THERMAL_GUARD
} DakProcessorPowerProfile;

typedef struct {
    void *context;
    uint32_t capabilities;
    /*
     * Must verify the concrete native adapter, target CPU and current topology
     * generation. Return DAK_PROCESSOR_UNSUPPORTED until the adapter has a
     * platform-specific qualification record; a capability bit alone is not
     * sufficient to authorize a hardware write.
     */
    DakProcessorStatus (*qualify_power_adapter)(
        void *context, uint32_t cpu_id, uint32_t topology_generation
    );
    DakProcessorStatus (*set_frequency_cap)(
        void *context, uint32_t cpu_id, uint32_t minimum_khz,
        uint32_t target_khz, uint32_t maximum_khz,
        uint32_t topology_generation
    );
    DakProcessorStatus (*set_power_profile)(
        void *context, uint32_t cpu_id, DakProcessorPowerProfile profile,
        uint32_t topology_generation
    );
    DakProcessorStatus (*debug_capture)(
        void *context, uint32_t cpu_id, uint32_t flags,
        uint32_t timeout_ms, uint8_t *buffer,
        size_t capacity, size_t *written
    );
    DakProcessorStatus (*verify_artifact)(
        void *context, const uint8_t *image, size_t image_size,
        const uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES],
        const uint8_t *signature, size_t signature_size
    );
    DakProcessorStatus (*stage_patch)(
        void *context, uint64_t generation,
        const uint8_t digest[DAK_PROCESSOR_DIGEST_BYTES],
        const uint8_t *image, size_t image_size, uint64_t *ticket
    );
    DakProcessorStatus (*activate_patch)(
        void *context, uint64_t ticket, uint64_t generation
    );
    DakProcessorStatus (*rollback_patch)(
        void *context, uint64_t ticket, uint64_t known_good_generation
    );
} DakProcessorPlatformOps;

DakProcessorStatus dak_processor_topology_validate(
    const ReaperLogicalCpu *cpus, size_t cpu_count,
    const DakProcessorTopology *topology
);

int dak_processor_affinity_contains(uint64_t affinity_mask, uint32_t cpu_id);
DakProcessorStatus dak_processor_select_next(
    const DakProcessorThread *threads, size_t thread_count,
    uint32_t cpu_id, uint64_t after_thread_id, size_t *selected_index
);

int dak_processor_thread_transition_valid(
    ReaperThreadState current, ReaperThreadState next
);

int dak_processor_core_offline_allowed(
    ReaperCpuState state, uint32_t runnable_threads,
    uint32_t active_interrupts, uint32_t held_locks,
    uint32_t dma_leases, uint32_t preempt_depth
);

DakProcessorStatus dak_processor_ap_startup_validate(
    int bootstrap_ready, int local_controller_ready,
    int stack_ready, int gdt_ready, int idt_ready,
    int per_cpu_ready, int trampoline_ready
);

DakProcessorStatus dak_processor_context_frame_validate(
    uintptr_t stack_base, size_t stack_size, uintptr_t saved_stack_pointer
);

DakProcessorStatus dak_processor_live_update_validate(
    const DakProcessorRevision *active,
    const DakProcessorRevision *candidate,
    const DakProcessorEvidence *evidence,
    int signature_valid, int abi_compatible,
    int safe_point, int quiescent, int rollback_ready
);

DakProcessorStatus dak_processor_power_request_validate(
    int request_in_range, int capability_granted, int native_adapter_ready
);

DakProcessorStatus dak_processor_debug_session_validate(
    const DakProcessorDebugSession *session,
    uint32_t logical_cpu_count
);

DakProcessorStatus dak_processor_apply_frequency_cap(
    const DakProcessorPlatformOps *ops,
    uint32_t cpu_id, uint32_t minimum_khz, uint32_t target_khz,
    uint32_t maximum_khz, uint32_t topology_generation
);

DakProcessorStatus dak_processor_apply_power_profile(
    const DakProcessorPlatformOps *ops, uint32_t cpu_id,
    DakProcessorPowerProfile profile, uint32_t topology_generation
);

DakProcessorStatus dak_processor_debug_capture(
    const DakProcessorPlatformOps *ops,
    const DakProcessorDebugSession *session,
    uint32_t logical_cpu_count, uint8_t *buffer,
    size_t buffer_capacity, size_t *bytes_written
);

DakProcessorStatus dak_processor_stage_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorRevision *active,
    const DakProcessorRevision *candidate,
    const DakProcessorEvidence *evidence,
    const uint8_t *image, size_t image_size,
    const uint8_t *signature, size_t signature_size,
    int abi_compatible, int safe_point, int quiescent,
    int rollback_ready, DakProcessorPatchTicket *ticket
);

DakProcessorStatus dak_processor_activate_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorPatchTicket *ticket,
    int safe_point, int quiescent
);

DakProcessorStatus dak_processor_rollback_patch(
    const DakProcessorPlatformOps *ops,
    const DakProcessorPatchTicket *ticket,
    uint64_t known_good_generation
);

const char *dak_processor_status_name(DakProcessorStatus status);

#ifdef __cplusplus
}
#endif

#endif
