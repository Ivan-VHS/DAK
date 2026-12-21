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
    assert(std::isfinite(info.peak) && info.peak > 0.0);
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


    /* Spatial PCM is rendered offline by VentuSample's C11 DSP and exposed
       through the same opaque, generation-bound audio-buffer registry. */
    std::vector<float> mono(2205u);
    for (std::size_t i = 0u; i < mono.size(); ++i) {
        mono[i] = static_cast<float>(0.2 * std::sin(
            2.0 * 3.141592653589793 * 440.0 * static_cast<double>(i) / 22050.0));
    }
    dak_ventu_spatial_request_v1 spatial{};
    spatial.struct_size = static_cast<uint32_t>(sizeof(spatial));
    spatial.sample_rate_hz = 22050u;
    spatial.frame_count = static_cast<uint64_t>(mono.size());
    spatial.x_m = 1.0f;
    spatial.y_m = 0.0f;
    spatial.z_m = -1.0f;
    spatial.gain = 0.8f;
    dak_ventu_preview_info_v1 spatialInfo{};
    assert(dak_ventu_spatial_render(store, mono.data(), &spatial, UINT64_C(4000),
                                    &spatialInfo) == DAK_CONTINUUM_OK);
    assert(spatialInfo.channels == 2u && spatialInfo.frame_count == mono.size());
    assert(spatialInfo.token != 0u && spatialInfo.generation == spatialInfo.token);
    const float *spatialSamples = nullptr;
    uint64_t spatialCount = 0u;
    assert(dak_ventu_preview_pin(spatialInfo.token, spatialInfo.generation,
                                 &spatialSamples, &spatialCount) == DAK_CONTINUUM_OK);
    assert(spatialSamples != nullptr && spatialCount == spatial.frame_count * 2u);
    assert(std::isfinite(spatialSamples[0]) && std::isfinite(spatialSamples[1]));
    assert(dak_ventu_preview_release(store, spatialInfo.token, spatialInfo.generation,
                                     UINT64_C(5000)) == DAK_CONTINUUM_OK);
    assert(dak_ventu_preview_unpin(spatialInfo.token, spatialInfo.generation) == DAK_CONTINUUM_OK);

    request.bars = DAK_VENTU_MAX_BARS + 1u;
    assert(dak_ventu_preview_render(store, &request, UINT64_C(3000), &info) == DAK_CONTINUUM_INVALID_ARGUMENT);

    dak_global_state_destroy(store);
    (void)std::puts("DAK VentuSample offline preview adapter: all tests passed");
    return 0;
}
