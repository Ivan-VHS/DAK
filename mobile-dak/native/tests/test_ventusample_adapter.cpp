#include <dak/continuum_state.h>
#include <dak/ventusample_adapter.h>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

int main()
{
    dak_global_state_store *store = dak_global_state_create(73u);
    assert(store != nullptr);

    dak_ventu_preview_request_v1 request{};
    request.struct_size = static_cast<uint32_t>(sizeof(request));
    request.style = 1u; // East Coast
    request.sample_rate_hz = 22050u;
    request.bars = 1u;
    request.bpm = 93u;
    request.seed = 2500;

    dak_ventu_preview_info_v1 info{};
    assert(dak_ventu_preview_render(store, &request, UINT64_C(1000), &info) == DAK_CONTINUUM_OK);
    assert(info.token != 0u && info.generation == info.token);
    assert(info.channels == 2u && info.sample_rate_hz == 22050u);
    assert(info.frame_count > 0u && info.frame_count <= UINT64_C(22050) * 10u);
    assert(std::isfinite(info.peak) && info.peak > 0.0 && info.peak <= 1.0);
    assert(std::isfinite(info.rms) && info.rms > 0.0);

    dak_global_state_view stateView{};
    assert(dak_global_state_acquire(store, &stateView) == DAK_CONTINUUM_OK);
    assert(stateView.snapshot->audio.status == static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE));
    assert((stateView.snapshot->audio.valid_fields & DAK_AUDIO_FIELD_BUFFER_TOKEN) != 0u);
    assert(stateView.snapshot->audio.buffer_token == info.token);
    assert(stateView.snapshot->audio.buffer_generation == info.generation);
    assert(stateView.snapshot->audio.frame_count == info.frame_count);
    assert(dak_global_state_release(&stateView) == DAK_CONTINUUM_OK);

    const float *samples = nullptr;
    uint64_t sampleCount = 0u;
    assert(dak_ventu_preview_pin(info.token, info.generation, &samples, &sampleCount) == DAK_CONTINUUM_OK);
    assert(samples != nullptr && sampleCount == info.frame_count * 2u);
    assert(std::isfinite(samples[0]));
    assert(dak_ventu_preview_release(store, info.token, info.generation, UINT64_C(2000)) == DAK_CONTINUUM_OK);
    assert(dak_ventu_preview_pin(info.token, info.generation, &samples, &sampleCount) == DAK_CONTINUUM_STALE_VIEW);
    /* An already-pinned pointer remains valid after retirement. */
    assert(std::isfinite(samples[0]));
    assert(dak_ventu_preview_unpin(info.token, info.generation) == DAK_CONTINUUM_OK);
    assert(dak_ventu_preview_unpin(info.token, info.generation) == DAK_CONTINUUM_STALE_VIEW);

    request.bars = DAK_VENTU_MAX_BARS + 1u;
    assert(dak_ventu_preview_render(store, &request, UINT64_C(3000), &info) == DAK_CONTINUUM_INVALID_ARGUMENT);

    dak_global_state_destroy(store);
    (void)std::puts("DAK VentuSample offline preview adapter: all tests passed");
    return 0;
}
