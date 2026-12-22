#pragma once

#include "dak/game/audio.h"
#include "potreby/combat.h"

#include <QString>
#include <QAudioSink>
#include <QIODevice>
#include <cstdint>
#include <vector>

class PotrebyAudioOutput final {
public:
    PotrebyAudioOutput() = default;
    ~PotrebyAudioOutput();

    PotrebyAudioOutput(const PotrebyAudioOutput &) = delete;
    PotrebyAudioOutput &operator=(const PotrebyAudioOutput &) = delete;

    bool start(const QString &asset_directory);
    void stop();
    bool ready() const noexcept;
    void emit_match_transitions(
        const PotrebyFighter previous_fighters[POTREBY_FIGHTER_COUNT],
        const PotrebyMatch &match,
        uint64_t tick_index);

private:
    struct StoredClip {
        uint64_t asset_id = 0U;
        uint32_t sample_rate_hz = 0U;
        uint16_t channels = 0U;
        std::vector<int16_t> samples;
    };

    bool load_bank(const QString &path, std::vector<StoredClip> &clips);
    void play(uint64_t asset_id, uint64_t tick_index, uint32_t volume,
              int32_t pan, uint8_t priority, uint8_t bus);
    void play_fighter_voice(const PotrebyFighter &fighter, uint64_t tick_index,
                            int32_t pan, uint8_t priority, uint32_t volume);
    static uint64_t voice_asset_for(const char *fighter_id) noexcept;

    DakGameAudioEngine *engine_ = nullptr;
    QAudioSink *sink_ = nullptr;
    QIODevice *pull_device_ = nullptr;
    std::vector<StoredClip> clips_;
    uint64_t cue_sequence_ = 0U;
};
