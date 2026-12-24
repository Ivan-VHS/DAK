#include "potreby_audio_system.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStandardPaths>
#include <QUrl>
#include <QtGlobal>

#include <algorithm>
#include <cstdint>

#ifndef POTREBY_AUDIO_BUILD_DIR
#define POTREBY_AUDIO_BUILD_DIR ""
#endif
#ifndef POTREBY_AUDIO_INSTALL_DIR
#define POTREBY_AUDIO_INSTALL_DIR ""
#endif

namespace {
void append16(QByteArray &out, uint16_t value)
{
    out.append(static_cast<char>(value & 0xffU));
    out.append(static_cast<char>((value >> 8U) & 0xffU));
}
void append32(QByteArray &out, uint32_t value)
{
    for (unsigned shift = 0U; shift < 32U; shift += 8U)
        out.append(static_cast<char>((value >> shift) & 0xffU));
}
QJsonDocument readJson(const QString &path, QString *error_out)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error_out) *error_out = QStringLiteral("Cannot open %1: %2").arg(path, file.errorString());
        return {};
    }
    QJsonParseError error{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error_out) *error_out = QStringLiteral("Invalid JSON %1: %2").arg(path, error.errorString());
        return {};
    }
    return doc;
}
QString cacheName(QString key)
{
    for (QChar &ch : key)
        if (!ch.isLetterOrNumber() && ch != QLatin1Char('-') && ch != QLatin1Char('_'))
            ch = QLatin1Char('_');
    return key + QStringLiteral(".wav");
}
QStringList arrayToStrings(const QJsonValue &value)
{
    QStringList out;
    for (const QJsonValue &entry : value.toArray()) {
        const QString text = entry.toString();
        if (!text.isEmpty()) out.push_back(text);
    }
    return out;
}
} // namespace

PotrebyAudioSystem::PotrebyAudioSystem(QObject *parent) : QObject(parent)
{
    for (size_t i = 0; i < players_.size(); ++i) {
        players_[i].setAudioOutput(&outputs_[i]);
        players_[i].setLoops(QMediaPlayer::Infinite);
        outputs_[i].setVolume(0.0);
    }
    fade_timer_.setInterval(20);
    QObject::connect(&fade_timer_, &QTimer::timeout, this, [this]() { tickCrossfade(); });
}

QString PotrebyAudioSystem::resolveAudioRoot() const
{
    const QStringList candidates = {
        qEnvironmentVariable("POTREBY_AUDIO_DIR"),
        QString::fromUtf8(POTREBY_AUDIO_BUILD_DIR),
        QString::fromUtf8(POTREBY_AUDIO_INSTALL_DIR),
        QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(QStringLiteral("../share/potreby/audio")),
        QDir(QDir::currentPath()).absoluteFilePath(QStringLiteral("projects/potreby/assets/audio")),
        QDir(QDir::currentPath()).absoluteFilePath(QStringLiteral("assets/audio"))
    };
    for (const QString &path : candidates)
        if (!path.isEmpty() && QFileInfo(QDir(path).filePath(QStringLiteral("audio-runtime.v1.json"))).isFile())
            return QDir(path).absolutePath();
    return {};
}

bool PotrebyAudioSystem::initialize(QString *error_out)
{
    audio_root_ = resolveAudioRoot();
    if (audio_root_.isEmpty()) {
        if (error_out) *error_out = QStringLiteral("Audio assets not found. Set POTREBY_AUDIO_DIR.");
        return false;
    }
    if (!loadManifest(error_out)) return false;
    const QString cache_dir = QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
        .filePath(QStringLiteral("Potreby/audio"));
    if (!QDir().mkpath(cache_dir)) {
        if (error_out) *error_out = QStringLiteral("Cannot create audio cache: %1").arg(cache_dir);
        return false;
    }
    if (!loadBank(QDir(audio_root_).filePath(QStringLiteral("banks/voice-bank.v1.json")), true, error_out))
        return false;
    if (!loadBank(QDir(audio_root_).filePath(QStringLiteral("banks/effect-bank.v1.json")), false, error_out))
        return false;
    if (!loadLooseEffects(error_out)) return false;
    setMasterVolume(55);
    return true;
}

bool PotrebyAudioSystem::loadManifest(QString *error_out)
{
    const QJsonDocument doc = readJson(QDir(audio_root_).filePath(QStringLiteral("audio-runtime.v1.json")), error_out);
    if (doc.isNull()) return false;
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("potreby.audio-runtime.v1")) {
        if (error_out) *error_out = QStringLiteral("Unsupported Potreby audio manifest schema.");
        return false;
    }
    const QJsonObject music = root.value(QStringLiteral("music")).toObject();
    const QJsonObject lists = music.value(QStringLiteral("playlists")).toObject();
    menu_track_ = arrayToStrings(lists.value(QStringLiteral("menu"))).value(0);
    battle_playlist_ = arrayToStrings(lists.value(QStringLiteral("battle")));
    victory_playlist_ = arrayToStrings(lists.value(QStringLiteral("victory")));
    defeat_playlist_ = arrayToStrings(lists.value(QStringLiteral("defeat")));
    music_volume_ = std::clamp(music.value(QStringLiteral("default_volume")).toDouble(0.62), 0.0, 1.0);
    fade_duration_ms_ = qMax(100, music.value(QStringLiteral("crossfade_ms")).toInt(900));
    if (menu_track_.isEmpty() || battle_playlist_.isEmpty()) {
        if (error_out) *error_out = QStringLiteral("Audio manifest requires menu and battle playlists.");
        return false;
    }
    return true;
}

bool PotrebyAudioSystem::writePcmWave(const QString &path, const QByteArray &pcm,
                                      int rate, int channels) const
{
    if (pcm.isEmpty() || rate <= 0 || channels < 1 || channels > 2 ||
        (pcm.size() % (channels * 2)) != 0) return false;
    const uint32_t data_size = static_cast<uint32_t>(pcm.size());
    QByteArray wav;
    wav.reserve(44 + pcm.size());
    wav.append("RIFF", 4); append32(wav, 36U + data_size);
    wav.append("WAVEfmt ", 8); append32(wav, 16U);
    append16(wav, 1U); append16(wav, static_cast<uint16_t>(channels));
    append32(wav, static_cast<uint32_t>(rate));
    append32(wav, static_cast<uint32_t>(rate * channels * 2));
    append16(wav, static_cast<uint16_t>(channels * 2)); append16(wav, 16U);
    wav.append("data", 4); append32(wav, data_size); wav.append(pcm);
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(wav) == wav.size();
}

QSoundEffect *PotrebyAudioSystem::addSound(const QString &key, const QString &path,
                                           qreal volume, bool loop)
{
    if (!QFileInfo(path).isFile()) return nullptr;
    auto owned = std::make_unique<QSoundEffect>();
    owned->setSource(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()));
    owned->setVolume(enabled_ ? std::clamp(volume, 0.0, 1.0) : 0.0);
    if (loop) owned->setLoopCount(QSoundEffect::Infinite);
    QSoundEffect *raw = owned.get();
    owned_sounds_.push_back(std::move(owned));
    sounds_.insert(key, SoundEntry{raw, volume});
    return raw;
}

QSoundEffect *PotrebyAudioSystem::addBankSound(const QString &key, const QByteArray &pcm,
                                               int rate, int channels, qreal volume)
{
    const QString dir = QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation))
        .filePath(QStringLiteral("Potreby/audio"));
    const QString path = QDir(dir).filePath(cacheName(key));
    if (!writePcmWave(path, pcm, rate, channels)) return nullptr;
    return addSound(key, path, volume);
}

bool PotrebyAudioSystem::loadBank(const QString &path, bool voice_bank, QString *error_out)
{
    const QJsonDocument doc = readJson(path, error_out);
    if (doc.isNull()) return false;
    const QJsonObject root = doc.object();
    const QJsonObject format = root.value(QStringLiteral("format")).toObject();
    if (format.value(QStringLiteral("encoding")).toString() != QStringLiteral("PCM_S16LE")) {
        if (error_out) *error_out = QStringLiteral("Unsupported audio bank encoding: %1").arg(path);
        return false;
    }
    const int rate = format.value(QStringLiteral("sample_rate_hz")).toInt(0);
    const int channels = format.value(QStringLiteral("channels")).toInt(0);
    if (rate <= 0 || channels <= 0) return false;
    for (const QJsonValue &value : root.value(QStringLiteral("clips")).toArray()) {
        const QJsonObject clip = value.toObject();
        const QString key = clip.value(QStringLiteral("clip_key")).toString();
        const QByteArray pcm = QByteArray::fromBase64(
            clip.value(QStringLiteral("pcm16le_base64")).toString().toLatin1());
        if (key.isEmpty() || pcm.isEmpty() || !addBankSound(key, pcm, rate, channels, voice_bank ? 0.58 : 0.8)) {
            if (error_out) *error_out = QStringLiteral("Invalid PCM clip in %1: %2").arg(path, key);
            return false;
        }
        if (voice_bank) {
            const QString fighter = clip.value(QStringLiteral("fighter_id")).toString();
            if (!fighter.isEmpty()) voices_.insert(fighter, sounds_.value(key));
        }
    }
    if (voice_bank && voices_.size() != 15) {
        if (error_out) *error_out = QStringLiteral("Voice bank must contain exactly 15 canonical fighters.");
        return false;
    }
    return true;
}

bool PotrebyAudioSystem::loadLooseEffects(QString *error_out)
{
    const QString sfx_dir = QDir(audio_root_).filePath(QStringLiteral("sfx"));
    const QStringList files = QDir(sfx_dir).entryList({QStringLiteral("*.wav")}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const QString key = QFileInfo(file).completeBaseName();
        if (!addSound(key, QDir(sfx_dir).filePath(file), 0.72)) {
            if (error_out) *error_out = QStringLiteral("Cannot load SFX: %1").arg(file);
            return false;
        }
    }
    const QString ambience = QDir(audio_root_).filePath(QStringLiteral("ambience"));
    for (const QString &file : {QStringLiteral("ambience_menu.wav"), QStringLiteral("ambience_arena_crowd.wav")}) {
        const QString path = QDir(ambience).filePath(file);
        if (QFileInfo(path).isFile()) addSound(QFileInfo(file).completeBaseName(), path, 0.22, true);
    }
    return true;
}

void PotrebyAudioSystem::startMusic(const QString &name)
{
    if (!enabled_ || paused_ || name.isEmpty()) return;
    const QString path = QDir(audio_root_).filePath(QStringLiteral("music/") + name);
    if (!QFileInfo(path).isFile()) return;
    const int target = active_deck_ < 0 ? 0 : 1 - active_deck_;
    const QUrl url = QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath());
    if (active_deck_ >= 0 && players_[static_cast<size_t>(active_deck_)].source() == url) return;
    players_[static_cast<size_t>(target)].stop();
    players_[static_cast<size_t>(target)].setSource(url);
    outputs_[static_cast<size_t>(target)].setVolume(0.0);
    players_[static_cast<size_t>(target)].play();
    fade_from_ = active_deck_;
    fade_to_ = target;
    fade_elapsed_ms_ = 0;
    if (fade_from_ < 0) active_deck_ = target;
    fade_timer_.start();
}

void PotrebyAudioSystem::tickCrossfade()
{
    if (fade_to_ < 0) { fade_timer_.stop(); return; }
    fade_elapsed_ms_ += fade_timer_.interval();
    const qreal progress = std::clamp(static_cast<qreal>(fade_elapsed_ms_) /
                                      static_cast<qreal>(fade_duration_ms_), 0.0, 1.0);
    if (fade_from_ >= 0)
        outputs_[static_cast<size_t>(fade_from_)].setVolume(enabled_ ? music_volume_ * (1.0 - progress) : 0.0);
    outputs_[static_cast<size_t>(fade_to_)].setVolume(enabled_ ? music_volume_ * progress : 0.0);
    if (progress >= 1.0) {
        if (fade_from_ >= 0) players_[static_cast<size_t>(fade_from_)].stop();
        active_deck_ = fade_to_;
        fade_from_ = fade_to_ = -1;
        fade_timer_.stop();
    }
}

void PotrebyAudioSystem::refreshMusicVolumes()
{
    if (fade_to_ >= 0) {
        const qreal progress = std::clamp(static_cast<qreal>(fade_elapsed_ms_) /
                                          static_cast<qreal>(fade_duration_ms_), 0.0, 1.0);
        if (fade_from_ >= 0)
            outputs_[static_cast<size_t>(fade_from_)].setVolume(enabled_ ? music_volume_ * (1.0 - progress) : 0.0);
        outputs_[static_cast<size_t>(fade_to_)].setVolume(enabled_ ? music_volume_ * progress : 0.0);
        return;
    }
    for (size_t i = 0; i < outputs_.size(); ++i)
        outputs_[i].setVolume(enabled_ && static_cast<int>(i) == active_deck_ ? music_volume_ : 0.0);
}

void PotrebyAudioSystem::playMenuMusic()
{
    startMusic(menu_track_);
    playSfx(QStringLiteral("ambience_menu"));
}
void PotrebyAudioSystem::playBattleMusic()
{
    if (battle_playlist_.isEmpty()) return;
    battle_cursor_ = (battle_cursor_ + 1) % battle_playlist_.size();
    startMusic(battle_playlist_.at(battle_cursor_));
    playSfx(QStringLiteral("ambience_arena_crowd"));
}
void PotrebyAudioSystem::playResultMusic(bool player_one_won)
{
    const QStringList &list = player_one_won ? victory_playlist_ : defeat_playlist_;
    if (!list.isEmpty()) startMusic(list.at(qMax(0, battle_cursor_) % list.size()));
    playSfx(player_one_won ? QStringLiteral("sfx_victory") : QStringLiteral("sfx_defeat"));
}
void PotrebyAudioSystem::playVoice(const QString &fighter_id)
{
    const SoundEntry entry = voices_.value(fighter_id);
    if (!enabled_ || paused_ || entry.effect == nullptr) return;
    entry.effect->stop(); entry.effect->play();
}
void PotrebyAudioSystem::playSfx(const QString &key)
{
    if (!enabled_ || paused_) return;
    if (key == QStringLiteral("ambience_menu")) {
        const SoundEntry battle = sounds_.value(QStringLiteral("ambience_arena_crowd"));
        if (battle.effect) battle.effect->stop();
    } else if (key == QStringLiteral("ambience_arena_crowd")) {
        const SoundEntry menu = sounds_.value(QStringLiteral("ambience_menu"));
        if (menu.effect) menu.effect->stop();
    }
    const SoundEntry entry = sounds_.value(key);
    if (entry.effect == nullptr) return;
    entry.effect->stop();
    entry.effect->play();
}
void PotrebyAudioSystem::playImpact(unsigned move_kind)
{
    if (move_kind == 0U) {
        playSfx(QStringLiteral("sfx_hit_light"));
        playSfx(QStringLiteral("potreby.sfx.hit.classic_arcade"));
    } else if (move_kind == 1U) {
        playSfx(QStringLiteral("sfx_hit_heavy"));
        playSfx(QStringLiteral("potreby.sfx.hit.neo_digital"));
    } else if (move_kind == 2U) {
        playSfx(QStringLiteral("sfx_overdrive"));
        playSfx(QStringLiteral("potreby.sfx.hit.heavyweight_cinematic"));
    }
}
void PotrebyAudioSystem::playRoundStart() { playSfx(QStringLiteral("sfx_round_start")); }

void PotrebyAudioSystem::setPaused(bool paused)
{
    if (paused_ == paused) return;
    paused_ = paused;
    for (QMediaPlayer &player : players_) {
        if (paused_) player.pause();
        else if (player.playbackState() == QMediaPlayer::PausedState) player.play();
    }
}
void PotrebyAudioSystem::setMasterVolume(int percent)
{
    voice_volume_percent_ = qBound(0, percent, 100);
    const qreal scale = static_cast<qreal>(voice_volume_percent_) / 100.0;
    for (const SoundEntry &entry : voices_)
        if (entry.effect) entry.effect->setVolume(enabled_ ? entry.volume * scale : 0.0);
}

void PotrebyAudioSystem::setEnabled(bool enabled)
{
    enabled_ = enabled;
    for (const SoundEntry &entry : sounds_)
        if (entry.effect) entry.effect->setVolume(enabled_ ? entry.volume : 0.0);
    setMasterVolume(voice_volume_percent_);
    refreshMusicVolumes();
}
