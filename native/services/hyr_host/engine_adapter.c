#include "dak/hyr/engine_adapter.h"

#include <string.h>

static int platform_ops_valid(const DakHyrPlatformOps *ops)
{
    return ops != NULL &&
        ops->abi_version == DAK_HYR_PLATFORM_ABI_VERSION &&
        ops->struct_size == (uint32_t)sizeof(*ops) &&
        ops->authorize != NULL &&
        ops->read_input_batch != NULL &&
        ops->submit_input_batch != NULL &&
        ops->acquire_surface != NULL &&
        ops->present != NULL &&
        ops->release_surface != NULL;
}

static int adapter_valid(const DakHyrEngineAdapter *adapter)
{
    return adapter != NULL &&
        adapter->abi_version == DAK_HYR_ENGINE_ADAPTER_ABI_VERSION &&
        adapter->struct_size == (uint32_t)sizeof(*adapter) &&
        adapter->initialized == 1u &&
        adapter->reserved == 0u;
}

static int platform_authorize(
    void *context, uint64_t session_id, uint64_t session_generation,
    uint64_t authority_epoch, uint64_t required_rights)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (!adapter_valid(adapter)) return -1;
    return adapter->platform.authorize(
        adapter->platform.context, session_id, session_generation,
        authority_epoch, required_rights
    );
}

static int platform_read_inputs(
    void *context, uint64_t after_sequence, uint64_t first_simulation_tick,
    uint32_t max_tick_lookahead, DakHyrInputEvent *events,
    uint32_t capacity, uint32_t *out_count)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (!adapter_valid(adapter)) return -1;
    return adapter->platform.read_input_batch(
        adapter->platform.context, after_sequence, first_simulation_tick,
        max_tick_lookahead, events, capacity, out_count
    );
}

static int platform_submit_inputs(
    void *context, const DakHyrInputEvent *events, uint32_t count)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (!adapter_valid(adapter)) return -1;
    return adapter->platform.submit_input_batch(
        adapter->platform.context, events, count
    );
}

static int engine_advance(
    void *context, uint64_t elapsed_ns, uint32_t max_steps,
    DakHyrStepReport *out_report)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    HyrReport report;
    if (!adapter_valid(adapter) || out_report == NULL) return -1;
    if (hyr_advance(&adapter->world, elapsed_ns, max_steps, &report) != HYR_OK) {
        return -1;
    }
    out_report->steps = report.steps;
    out_report->tick = report.tick;
    out_report->backlog = report.backlog;
    return 0;
}

static int platform_acquire_surface(void *context, DakHyrSurface *out_surface)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (!adapter_valid(adapter) || out_surface == NULL) return -1;
    return adapter->platform.acquire_surface(adapter->platform.context, out_surface);
}

static int engine_render(void *context, const DakHyrSurface *surface)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    HyrSurface target;
    if (!adapter_valid(adapter) || surface == NULL ||
        surface->pixel_format != DAK_HYR_HOST_PIXEL_ARGB8888) {
        return -1;
    }
    target.pixels = surface->pixels;
    target.buffer_bytes = surface->buffer_bytes;
    target.width = surface->width;
    target.height = surface->height;
    target.pitch_pixels = surface->pitch_pixels;
    return hyr_render(
        &adapter->world, target, adapter->camera, adapter->clear_argb
    ) == HYR_OK ? 0 : -1;
}

static int platform_present(void *context, const DakHyrSurface *surface)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (!adapter_valid(adapter) || surface == NULL) return -1;
    return adapter->platform.present(adapter->platform.context, surface);
}

static void platform_release_surface(void *context, const DakHyrSurface *surface)
{
    DakHyrEngineAdapter *adapter = (DakHyrEngineAdapter *)context;
    if (adapter_valid(adapter) && surface != NULL) {
        adapter->platform.release_surface(adapter->platform.context, surface);
    }
}

DakHyrEngineAdapterStatus dak_hyr_engine_adapter_init(
    DakHyrEngineAdapter *adapter, const DakHyrPlatformOps *platform,
    uint64_t world_id, uint32_t tick_rate_hz, HyrCamera camera,
    uint32_t clear_argb)
{
    if (adapter == NULL || platform == NULL || world_id == 0u ||
        tick_rate_hz == 0u || tick_rate_hz > 1000u ||
        camera.zoom <= 0 || camera.zoom > 16 * HYR_Q16_ONE) {
        return DAK_HYR_ENGINE_ADAPTER_INVALID_ARGUMENT;
    }
    if (platform->abi_version != DAK_HYR_PLATFORM_ABI_VERSION ||
        platform->struct_size != (uint32_t)sizeof(*platform)) {
        return DAK_HYR_ENGINE_ADAPTER_ABI_MISMATCH;
    }
    if (!platform_ops_valid(platform)) {
        return DAK_HYR_ENGINE_ADAPTER_INVALID_ARGUMENT;
    }
    memset(adapter, 0, sizeof(*adapter));
    if (hyr_world_init(&adapter->world, world_id, tick_rate_hz) != HYR_OK) {
        return DAK_HYR_ENGINE_ADAPTER_ENGINE_FAILURE;
    }
    adapter->abi_version = DAK_HYR_ENGINE_ADAPTER_ABI_VERSION;
    adapter->struct_size = (uint32_t)sizeof(*adapter);
    adapter->initialized = 1u;
    adapter->platform = *platform;
    adapter->camera = camera;
    adapter->clear_argb = clear_argb;
    return DAK_HYR_ENGINE_ADAPTER_OK;
}

DakHyrEngineAdapterStatus dak_hyr_engine_adapter_get_host_ops(
    DakHyrEngineAdapter *adapter, DakHyrHostOps *out_ops)
{
    if (!adapter_valid(adapter) || out_ops == NULL) {
        return DAK_HYR_ENGINE_ADAPTER_NOT_INITIALIZED;
    }
    memset(out_ops, 0, sizeof(*out_ops));
    out_ops->abi_version = DAK_HYR_HOST_ABI_VERSION;
    out_ops->struct_size = (uint32_t)sizeof(*out_ops);
    out_ops->context = adapter;
    out_ops->authorize = platform_authorize;
    out_ops->read_input_batch = platform_read_inputs;
    out_ops->submit_input_batch = platform_submit_inputs;
    out_ops->advance = engine_advance;
    out_ops->acquire_surface = platform_acquire_surface;
    out_ops->render = engine_render;
    out_ops->present = platform_present;
    out_ops->release_surface = platform_release_surface;
    return DAK_HYR_ENGINE_ADAPTER_OK;
}

HyrWorld *dak_hyr_engine_adapter_world(DakHyrEngineAdapter *adapter)
{
    return adapter_valid(adapter) ? &adapter->world : NULL;
}

DakHyrEngineAdapterStatus dak_hyr_engine_adapter_stop(DakHyrEngineAdapter *adapter)
{
    if (!adapter_valid(adapter)) return DAK_HYR_ENGINE_ADAPTER_NOT_INITIALIZED;
    adapter->initialized = 0u;
    return DAK_HYR_ENGINE_ADAPTER_OK;
}
