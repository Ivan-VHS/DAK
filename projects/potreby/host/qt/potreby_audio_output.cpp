#include "potreby_audio_output.hpp"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMediaDevices>
#include <QtEndian>

#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>

namespace {
constexpr uint32_t audio_sample_rate_hz = 48000U;
constexpr uint8_t combat_bus = DAK_GAME_AUDIO_BUS_COMBAT;
constexpr uint64_t classic_hit_asset = 2001U;
constexpr uint64_t neo_hit_asset = 2002U;
constexpr uint64_t cinematic_hit_asset = 2003U;

class AudioPullDevice final : public QIODevice {
public:
    explicit AudioPullDevice(DakGameAudioEngine *engine, QObject *parent = nullptr)
        : QIODevice(parent), engine_(engine) {}

protected:
    qint64 readData(char *destination, qint64 max_size) override
    {
        if (engine_ == nullptr || destination == nullptr || max_size <= 0) return 0;
        constexpr size_t bytes_per_frame = sizeof(int16_t) * 2U;
        constexpr size_t max_frames = DAK_GAME_AUDIO_MAX_BLOCK_FRAMES;
        const size_t requested = static_cast<size_t>(max_size);
        const size_t total_frames = requested / bytes_per_frame;
        size_t rendered_frames = 0U;
        int16_t scratch[max_frames * 2U]{};
        while (rendered_frames < total_frames) {
            const size_t count = std::min(max_frames, total_frames - rendered_frames);
            if (dak_game_audio_render(engine_, scratch, count) != DAK_GAME_AUDIO_OK) {
                std::memset(destination + rendered_frames * bytes_per_frame, 0,
                            (total_frames - rendered_frames) * bytes_per_frame);
                return static_cast<qint64>(total_frames * bytes_per_frame);
            }
            std::memcpy(destination + rendered_frames * bytes_per_frame, scratch,
                        count * bytes_per_frame);
            rendered_frames += count;
        }
        return static_cast<qint64>(rendered_frames * bytes_per_frame);
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    DakGameAudioEngine *engine_ = nullptr;
};
}

PotrebyAudioOutput::~PotrebyAudioOutput()
{
    stop();
}

bool PotrebyAudioOutput::load_bank(const QString &path, std::vector<StoredClip> &clips)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonParseError parse_error{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) return false;

    const QJsonObject root = document.object();
    const QJsonObject format = root.value(QStringLiteral("format")).toObject();
    if (format.value(QStringLiteral("sample_rate_hz")).toInt() != static_cast<int>(audio_sample_rate_hz) ||
        format.value(QStringLiteral("channels")).toInt() != 1 ||
        format.value(QStringLiteral("encoding")).toString() != QStringLiteral("PCM_S16LE")) {
        return false;
    }

    const QJsonArray entries = root.value(QStringLiteral("clips")).toArray();
    if (entries.isEmpty()) return false;
    for (const QJsonValue &value : entries) {
        if (!value.isObject()) return false;
        const QJsonObject item = value.toObject();
        const uint64_t asset_id = static_cast<uint64_t>(item.value(QStringLiteral("asset_id")).toVariant().toULongLong());
        const uint64_t frame_count = static_cast<uint64_t>(item.value(QStringLiteral("frame_count")).toVariant().toULongLong());
        const uint32_t sample_rate = static_cast<uint32_t>(item.value(QStringLiteral("sample_rate_hz")).toInt());
        const int channels = item.value(QStringLiteral("channels")).toInt();
        if (asset_id == 0U || frame_count == 0U || sample_rate != audio_sample_rate_hz ||
            channels != 1 || item.value(QStringLiteral("encoding")).toString() != QStringLiteral("PCM_S16LE")) {
            return false;
        }
        const QByteArray encoded = item.value(QStringLiteral("pcm16le_base64")).toString().toLatin1();
        const QByteArray pcm = QByteArray::fromBase64(encoded);
        if (pcm.size() <= 0 || (pcm.size() % static_cast<qsizetype>(sizeof(int16_t))) != 0 ||
            static_cast<uint64_t>(pcm.size() / static_cast<qsizetype>(sizeof(int16_t))) != frame_count) {
            return false;
        }

        StoredClip clip;
        clip.asset_id = asset_id;
        clip.sample_rate_hz = sample_rate;
        clip.channels = static_cast<uint16_t>(channels);
        clip.samples.resize(static_cast<size_t>(frame_count));
        const auto *bytes = reinterpret_cast<const uchar *>(pcm.constData());
        for (size_t sample = 0U; sample < clip.samples.size(); ++sample) {
            clip.samples[sample] = qFromLittleEndian<qint16>(bytes + sample * sizeof(int16_t));
        }
        const auto duplicate = std::find_if(clips.begin(), clips.end(),
            [asset_id](const StoredClip &candidate) { return candidate.asset_id == asset_id; });
        if (duplicate != clips.end()) return false;
        clips.push_back(std::move(clip));
    }
    return true;
}

bool PotrebyAudioOutput::start(const QString &asset_directory)
{
    stop();
    std::vector<StoredClip> loaded;
    loaded.reserve(18U);
    if (!load_bank(asset_directory + QStringLiteral("/voice-bank.v1.json"), loaded) ||
        !load_bank(asset_directory + QStringLiteral("/effect-bank.v1.json"), loaded)) {
        return false;
    }

    const QAudioDevice output = QMediaDevices::defaultAudioOutput();
    if (output.isNull()) return false;
    QAudioFormat format;
    format.setSampleRate(static_cast<int>(audio_sample_rate_hz));
    format.setChannelCount(2);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!output.isFormatSupported(format)) return false;

    DakGameAudioConfig config = dak_game_audio_default_config();
    config.sample_rate_hz = audio_sample_rate_hz;
    config.voice_capacity = 24U;
    config.command_capacity = 256U;
    engine_ = dak_game_audio_create(&config);
    if (engine_ == nullptr) return false;

    clips_ = std::move(loaded);
    for (const StoredClip &clip : clips_) {
        DakGameAudioClip native_clip{};
        native_clip.struct_size = static_cast<uint32_t>(sizeof(native_clip));
        native_clip.sample_rate_hz = clip.sample_rate_hz;
        native_clip.asset_id = clip.asset_id;
        native_clip.samples = clip.samples.data();
        native_clip.frame_count = static_cast<uint64_t>(clip.samples.size());
        native_clip.channels = clip.channels;
        if (dak_game_audio_register_clip(engine_, &native_clip) != DAK_GAME_AUDIO_OK) {
            stop();
            return false;
        }
    }

    auto *device = new AudioPullDevice(engine_);
    if (!device->open(QIODevice::ReadOnly)) {
        delete device;
        stop();
        return false;
    }
    auto *sink = new QAudioSink(output, format);
    sink->setBufferSize(4096 * static_cast<int>(sizeof(int16_t) * 2U));
    sink->start(device);
    if (sink->error() != QAudio::NoError) {
        sink->stop();
        device->close();
        delete sink;
        delete device;
        stop();
        return false;
    }
    pull_device_ = device;
    sink_ = sink;
    cue_sequence_ = 0U;
    return true;
}

void PotrebyAudioOutput::stop()
{
    if (sink_ != nullptr) {
        sink_->stop();
        delete sink_;
        sink_ = nullptr;
    }
    if (pull_device_ != nullptr) {
        pull_device_->close();
        delete pull_device_;
        pull_device_ = nullptr;
    }
    if (engine_ != nullptr) {
        dak_game_audio_destroy(engine_);
        engine_ = nullptr;
    }
    clips_.clear();
    cue_sequence_ = 0U;
}

bool PotrebyAudioOutput::ready() const noexcept
{
    return engine_ != nullptr && sink_ != nullptr;
}

void PotrebyAudioOutput::play(uint64_t asset_id, uint64_t tick_index, uint32_t volume,
                              int32_t pan, uint8_t priority, uint8_t bus)
{
    if (!ready() || cue_sequence_ == std::numeric_limits<uint64_t>::max()) return;
    DakGameAudioCue cue{};
    cue.struct_size = static_cast<uint32_t>(sizeof(cue));
    cue.sequence = ++cue_sequence_;
    cue.tick_index = tick_index;
    cue.asset_id = asset_id;
    cue.entity_index = UINT32_MAX;
    cue.entity_generation = 0U;
    cue.volume_permille = std::min(volume, 1000U);
    cue.pan_permille = std::clamp(pan, -1000, 1000);
    cue.priority = priority;
    cue.bus_id = bus;
    cue.loop = 0U;
    (void)dak_game_audio_enqueue(engine_, &cue);
}

uint64_t PotrebyAudioOutput::voice_asset_for(const char *fighter_id) noexcept
{
    static const char *const ids[POTREBY_ROSTER_COUNT] = {
        "ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
        "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty"
    };
    if (fighter_id == nullptr) return 0U;
    for (uint64_t index = 0U; index < POTREBY_ROSTER_COUNT; ++index) {
        if (std::strcmp(fighter_id, ids[index]) == 0) return 1001U + index;
    }
    return 0U;
}

void PotrebyAudioOutput::play_fighter_voice(const PotrebyFighter &fighter,
                                            uint64_t tick_index, int32_t pan,
                                            uint8_t priority, uint32_t volume)
{
    if (fighter.definition == nullptr) return;
    const uint64_t asset_id = voice_asset_for(fighter.definition->id);
    if (asset_id != 0U) play(asset_id, tick_index, volume, pan, priority, combat_bus);
}

void PotrebyAudioOutput::emit_match_transitions(
    const PotrebyFighter previous_fighters[POTREBY_FIGHTER_COUNT],
    const PotrebyMatch &match, uint64_t tick_index)
{
    if (!ready()) return;
    for (uint8_t index = 0U; index < POTREBY_FIGHTER_COUNT; ++index) {
        const PotrebyFighter &before = previous_fighters[index];
        const PotrebyFighter &fighter = match.fighters[index];
        const int32_t pan = std::clamp((fighter.x_px - 480) * 2, -1000, 1000);

        if (before.state != POTREBY_STATE_ACTIVE && fighter.state == POTREBY_STATE_ACTIVE) {
            play_fighter_voice(fighter, tick_index, pan, 70U, 820U);
        }

        if (before.state == fighter.state) continue;
        if (fighter.state == POTREBY_STATE_BLOCKSTUN) {
            play_fighter_voice(fighter, tick_index, pan, 130U, 900U);
            play(classic_hit_asset, tick_index, 900U, pan, 130U, combat_bus);
        } else if (fighter.state == POTREBY_STATE_HITSTUN) {
            play_fighter_voice(fighter, tick_index, pan, 180U, 1000U);
            const PotrebyFighter &attacker = match.fighters[1U - index];
            const uint64_t effect = attacker.current_move == POTREBY_MOVE_HEAVY
                ? cinematic_hit_asset : neo_hit_asset;
            play(effect, tick_index, 1000U, pan, 180U, combat_bus);
        } else if (fighter.state == POTREBY_STATE_KO) {
            play_fighter_voice(fighter, tick_index, pan, 240U, 1000U);
            play(cinematic_hit_asset, tick_index, 1000U, pan, 240U, combat_bus);
        }
    }
}
