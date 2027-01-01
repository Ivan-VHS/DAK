#ifndef DAK_HYR_ENGINE_ADAPTER_H
#define DAK_HYR_ENGINE_ADAPTER_H

#include "dak/hyr/host.h"
#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_HYR_PLATFORM_ABI_VERSION 1u
#define DAK_HYR_ENGINE_ADAPTER_ABI_VERSION 1u

typedef enum dak_hyr_engine_adapter_status {
    DAK_HYR_ENGINE_ADAPTER_OK = 0,
    DAK_HYR_ENGINE_ADAPTER_INVALID_ARGUMENT = -1,
    DAK_HYR_ENGINE_ADAPTER_ABI_MISMATCH = -2,
    DAK_HYR_ENGINE_ADAPTER_ENGINE_FAILURE = -3,
    DAK_HYR_ENGINE_ADAPTER_NOT_INITIALIZED = -4
} DakHyrEngineAdapterStatus;

/*
 * The platform supplies authority, input and surface lifecycle only.
 * HYR supplies fixed-step simulation and the ARGB8888 software renderer.
 * The platform context must outlive the engine adapter and every host session
 * created from the generated DakHyrHostOps table.
 */
typedef struct dak_hyr_platform_ops {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    int (*authorize)(
        void *context,
        uint64_t session_id,
        uint64_t session_generation,
        uint64_t authority_epoch,
        uint64_t required_rights
    );
    int (*read_input_batch)(
        void *context,
        uint64_t after_sequence,
        uint64_t first_simulation_tick,
        uint32_t max_tick_lookahead,
        DakHyrInputEvent *events,
        uint32_t capacity,
        uint32_t *out_count
    );
    int (*submit_input_batch)(
        void *context,
        const DakHyrInputEvent *events,
        uint32_t count
    );
    int (*acquire_surface)(void *context, DakHyrSurface *out_surface);
    int (*present)(void *context, const DakHyrSurface *surface);
    void (*release_surface)(void *context, const DakHyrSurface *surface);
} DakHyrPlatformOps;

typedef struct dak_hyr_engine_adapter {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t initialized;
    uint32_t reserved;
    DakHyrPlatformOps platform;
    HyrWorld world;
    HyrCamera camera;
    uint32_t clear_argb;
} DakHyrEngineAdapter;

/* Initialize one unprivileged HYR world. Storage is caller-owned and allocation-free. */
DakHyrEngineAdapterStatus dak_hyr_engine_adapter_init(
    DakHyrEngineAdapter *adapter,
    const DakHyrPlatformOps *platform,
    uint64_t world_id,
    uint32_t tick_rate_hz,
    HyrCamera camera,
    uint32_t clear_argb
);

/* Build the DAK frame-host callback table for dak_hyr_host_session_init. */
DakHyrEngineAdapterStatus dak_hyr_engine_adapter_get_host_ops(
    DakHyrEngineAdapter *adapter,
    DakHyrHostOps *out_ops
);

/* Reaper/game policy may use the public HYR API through this user-space world. */
HyrWorld *dak_hyr_engine_adapter_world(DakHyrEngineAdapter *adapter);

/* Call only after the associated DAK host session has been stopped. */
DakHyrEngineAdapterStatus dak_hyr_engine_adapter_stop(
    DakHyrEngineAdapter *adapter
);

#ifdef __cplusplus
}
#endif

#endif
