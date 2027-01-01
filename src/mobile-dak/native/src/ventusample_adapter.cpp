#include <dak/ventusample_adapter.h>

#include "generator.hpp"
#include "spatial_audio.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <limits>
#include <new>
#include <unordered_map>
#include <utility>

namespace {

struct PreviewEntry {
    std::shared_ptr<ventu::AudioBuffer> audio;
    dak_global_state_store *owner_store{nullptr};
    uint64_t generation{0u};
    uint32_t pins{0u};
    bool retired{false};
};

std::mutex g_preview_mutex;
std::mutex g_publication_mutex;
std::unordered_map<uint64_t, PreviewEntry> g_previews;
std::atomic<uint64_t> g_next_token{1u};

void erase_if_retired(std::unordered_map<uint64_t, PreviewEntry>::iterator it)
{
    if (it != g_previews.end() && it->second.retired && it->second.pins == 0u) {
        g_previews.erase(it);
    }
}

bool request_valid(const dak_ventu_preview_request_v1 *request)
{
    return request != nullptr &&
        request->struct_size == static_cast<uint32_t>(sizeof(*request)) &&
        request->style < DAK_VENTU_STYLE_COUNT &&
        request->sample_rate_hz >= 22050u &&
        request->sample_rate_hz <= 44100u &&
        (request->sample_rate_hz == 22050u || request->sample_rate_hz == 44100u) &&
        request->bars >= 1u &&
        request->bars <= DAK_VENTU_MAX_BARS &&
        request->bpm >= 60u &&
        request->bpm <= 180u;
}

dak_continuum_result publish_stale_audio(
    dak_global_state_store *store,
    uint64_t timestamp_ns)
{
    dak_audio_snapshot_v1 snapshot{};
    snapshot.struct_size = static_cast<uint32_t>(sizeof(snapshot));
    snapshot.status = static_cast<uint32_t>(DAK_PROVIDER_STALE);
    snapshot.source_timestamp_ns = timestamp_ns;
    return dak_global_state_publish_audio(store, &snapshot);
}

} // namespace

extern "C" dak_continuum_result dak_ventu_preview_render(
    dak_global_state_store *store,
    const dak_ventu_preview_request_v1 *request,
    uint64_t source_timestamp_ns,
    dak_ventu_preview_info_v1 *out_info)
{
    if (store == nullptr || out_info == nullptr || !request_valid(request)) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    try {
        ventu::Parameters parameters{};
        parameters.style = static_cast<ventu::Style>(request->style);
        parameters.target = ventu::Target::FullLoop;
        parameters.bpm = static_cast<int>(request->bpm);
        parameters.bars = static_cast<int>(request->bars);
        parameters.variations = 1;
        parameters.seed = request->seed;
        parameters.sampleRate = static_cast<int>(request->sample_rate_hz);
        parameters.lowPassHz = std::min(
            18000,
            static_cast<int>(static_cast<double>(request->sample_rate_hz) * 0.49));
        parameters.microHumanize = false;
        parameters.stochasticEnabled = false;

        if (!ventu::validate(parameters).empty()) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        auto audio = std::make_shared<ventu::AudioBuffer>(ventu::render(parameters, 0));
        if (audio->channels != 2 || audio->sampleRate != static_cast<int>(request->sample_rate_hz) ||
            audio->samples.empty() || audio->samples.size() % 2u != 0u ||
            audio->frames() > static_cast<std::size_t>(audio->sampleRate) * 10u) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        const ventu::AudioStats stats = ventu::measure(*audio);
        if (!std::isfinite(stats.peak) || !std::isfinite(stats.rms) ||
            stats.peak < 0.0 || stats.rms < 0.0) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        uint64_t token = g_next_token.fetch_add(1u, std::memory_order_relaxed);
        if (token == 0u || token > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        std::lock_guard<std::mutex> publication_lock(g_publication_mutex);
        {
            std::lock_guard<std::mutex> lock(g_preview_mutex);
            for (auto it = g_previews.begin(); it != g_previews.end();) {
                if (it->second.retired && it->second.pins == 0u) {
                    it = g_previews.erase(it);
                } else {
                    ++it;
                }
            }
            if (g_previews.size() >= DAK_VENTU_MAX_ACTIVE_PREVIEWS) {
                return DAK_CONTINUUM_NO_MEMORY;
            }
            PreviewEntry entry{};
            entry.audio = audio;
            entry.owner_store = store;
            entry.generation = token;
            g_previews.emplace(token, std::move(entry));
        }

        dak_audio_snapshot_v1 snapshot{};
        snapshot.struct_size = static_cast<uint32_t>(sizeof(snapshot));
        snapshot.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
        snapshot.valid_fields =
            DAK_AUDIO_FIELD_FORMAT |
            DAK_AUDIO_FIELD_POSITION |
            DAK_AUDIO_FIELD_LEVELS |
            DAK_AUDIO_FIELD_BUFFER_TOKEN;
        snapshot.sample_rate_hz = static_cast<uint32_t>(audio->sampleRate);
        snapshot.channels = static_cast<uint32_t>(audio->channels);
        snapshot.source_timestamp_ns = source_timestamp_ns;
        snapshot.buffer_token = token;
        snapshot.buffer_generation = token;
        snapshot.frame_count = static_cast<uint64_t>(audio->frames());
        snapshot.peak = stats.peak;
        snapshot.rms = stats.rms;

        const dak_continuum_result published =
            dak_global_state_publish_audio(store, &snapshot);
        if (published != DAK_CONTINUUM_OK) {
            std::lock_guard<std::mutex> lock(g_preview_mutex);
            const auto it = g_previews.find(token);
            if (it != g_previews.end()) {
                it->second.retired = true;
                erase_if_retired(it);
            }
            return published;
        }

        dak_ventu_preview_info_v1 info{};
        info.struct_size = static_cast<uint32_t>(sizeof(info));
        info.sample_rate_hz = snapshot.sample_rate_hz;
        info.channels = snapshot.channels;
        info.token = token;
        info.generation = token;
        info.frame_count = snapshot.frame_count;
        info.peak = stats.peak;
        info.rms = stats.rms;
        *out_info = info;
        return DAK_CONTINUUM_OK;
    } catch (const std::bad_alloc &) {
        return DAK_CONTINUUM_NO_MEMORY;
    } catch (...) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
}


extern "C" dak_continuum_result dak_ventu_spatial_render(
    dak_global_state_store *store,
    const float *mono_samples,
    const dak_ventu_spatial_request_v1 *request,
    uint64_t source_timestamp_ns,
    dak_ventu_preview_info_v1 *out_info)
{
    if (store == nullptr || mono_samples == nullptr || request == nullptr || out_info == nullptr ||
        request->struct_size != static_cast<uint32_t>(sizeof(*request)) ||
        request->frame_count == 0u || request->frame_count > VENTU_SPATIAL_MAX_FRAMES ||
        request->frame_count > static_cast<uint64_t>(std::numeric_limits<std::size_t>::max() / 2u)) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    try {
        auto audio = std::make_shared<ventu::AudioBuffer>();
        audio->sampleRate = static_cast<int>(request->sample_rate_hz);
        audio->channels = 2;
        audio->samples.resize(static_cast<std::size_t>(request->frame_count) * 2u);

        const ventu_spatial_position_v1 position{
            request->x_m, request->y_m, request->z_m, request->gain
        };
        const ventu_spatial_status render_status = ventu_spatial_render_mono_v1(
            mono_samples,
            request->frame_count,
            request->sample_rate_hz,
            &position,
            audio->samples.data(),
            static_cast<uint64_t>(audio->samples.size()));
        if (render_status != VENTU_SPATIAL_OK) {
            return render_status == VENTU_SPATIAL_LIMIT_EXCEEDED
                ? DAK_CONTINUUM_OUT_OF_RANGE : DAK_CONTINUUM_INVALID_ARGUMENT;
        }

        const ventu::AudioStats stats = ventu::measure(*audio);
        if (!std::isfinite(stats.peak) || !std::isfinite(stats.rms) ||
            stats.peak < 0.0 || stats.rms < 0.0) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        const uint64_t token = g_next_token.fetch_add(1u, std::memory_order_relaxed);
        if (token == 0u || token > static_cast<uint64_t>(std::numeric_limits<int64_t>::max())) {
            return DAK_CONTINUUM_OUT_OF_RANGE;
        }

        std::lock_guard<std::mutex> publication_lock(g_publication_mutex);
        {
            std::lock_guard<std::mutex> lock(g_preview_mutex);
            for (auto it = g_previews.begin(); it != g_previews.end();) {
                if (it->second.retired && it->second.pins == 0u) {
                    it = g_previews.erase(it);
                } else {
                    ++it;
                }
            }
            if (g_previews.size() >= DAK_VENTU_MAX_ACTIVE_PREVIEWS) {
                return DAK_CONTINUUM_NO_MEMORY;
            }
            PreviewEntry entry{};
            entry.audio = audio;
            entry.owner_store = store;
            entry.generation = token;
            g_previews.emplace(token, std::move(entry));
        }

        dak_audio_snapshot_v1 snapshot{};
        snapshot.struct_size = static_cast<uint32_t>(sizeof(snapshot));
        snapshot.status = static_cast<uint32_t>(DAK_PROVIDER_AVAILABLE);
        snapshot.valid_fields = DAK_AUDIO_FIELD_FORMAT | DAK_AUDIO_FIELD_LEVELS |
            DAK_AUDIO_FIELD_BUFFER_TOKEN;
        snapshot.sample_rate_hz = static_cast<uint32_t>(audio->sampleRate);
        snapshot.channels = static_cast<uint32_t>(audio->channels);
        snapshot.source_timestamp_ns = source_timestamp_ns;
        snapshot.buffer_token = token;
        snapshot.buffer_generation = token;
        snapshot.frame_count = request->frame_count;
        snapshot.peak = stats.peak;
        snapshot.rms = stats.rms;

        const dak_continuum_result published = dak_global_state_publish_audio(store, &snapshot);
        if (published != DAK_CONTINUUM_OK) {
            std::lock_guard<std::mutex> lock(g_preview_mutex);
            const auto it = g_previews.find(token);
            if (it != g_previews.end()) {
                it->second.retired = true;
                erase_if_retired(it);
            }
            return published;
        }

        dak_ventu_preview_info_v1 info{};
        info.struct_size = static_cast<uint32_t>(sizeof(info));
        info.sample_rate_hz = snapshot.sample_rate_hz;
        info.channels = snapshot.channels;
        info.token = token;
        info.generation = token;
        info.frame_count = snapshot.frame_count;
        info.peak = stats.peak;
        info.rms = stats.rms;
        *out_info = info;
        return DAK_CONTINUUM_OK;
    } catch (const std::bad_alloc &) {
        return DAK_CONTINUUM_NO_MEMORY;
    } catch (...) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
}

extern "C" dak_continuum_result dak_ventu_preview_pin(
    uint64_t token,
    uint64_t generation,
    const float **out_samples,
    uint64_t *out_sample_count)
{
    if (token == 0u || generation == 0u || out_samples == nullptr ||
        out_sample_count == nullptr) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    std::lock_guard<std::mutex> lock(g_preview_mutex);
    const auto it = g_previews.find(token);
    if (it == g_previews.end() || it->second.retired ||
        it->second.generation != generation || !it->second.audio) {
        return DAK_CONTINUUM_STALE_VIEW;
    }
    if (it->second.pins == UINT32_MAX) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }

    ++it->second.pins;
    *out_samples = it->second.audio->samples.data();
    *out_sample_count = static_cast<uint64_t>(it->second.audio->samples.size());
    return DAK_CONTINUUM_OK;
}

extern "C" dak_continuum_result dak_ventu_preview_unpin(
    uint64_t token,
    uint64_t generation)
{
    if (token == 0u || generation == 0u) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    std::lock_guard<std::mutex> lock(g_preview_mutex);
    const auto it = g_previews.find(token);
    if (it == g_previews.end() || it->second.generation != generation ||
        it->second.pins == 0u) {
        return DAK_CONTINUUM_STALE_VIEW;
    }
    --it->second.pins;
    erase_if_retired(it);
    return DAK_CONTINUUM_OK;
}

extern "C" dak_continuum_result dak_ventu_preview_release(
    dak_global_state_store *store,
    uint64_t token,
    uint64_t generation,
    uint64_t source_timestamp_ns)
{
    if (store == nullptr || token == 0u || generation == 0u) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    std::lock_guard<std::mutex> publication_lock(g_publication_mutex);
    {
        std::lock_guard<std::mutex> lock(g_preview_mutex);
        const auto it = g_previews.find(token);
        if (it == g_previews.end() || it->second.generation != generation ||
            it->second.owner_store != store) {
            return DAK_CONTINUUM_STALE_VIEW;
        }
        it->second.retired = true;
        erase_if_retired(it);
    }
    return publish_stale_audio(store, source_timestamp_ns);
}
