#ifndef POTREBY_AUDIO_SYSTEM_H
#define POTREBY_AUDIO_SYSTEM_H

#include <QAudioOutput>
#include <QHash>
#include <QMediaPlayer>
#include <QObject>
#include <QSoundEffect>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <array>
#include <memory>
#include <vector>

class PotrebyAudioSystem final : public QObject {
public:
    explicit PotrebyAudioSystem(QObject *parent = nullptr);

    bool initialize(QString *error_out = nullptr);
    void playMenuMusic();
    void playBattleMusic();
    void playResultMusic(bool player_one_won);
    void playVoice(const QString &fighter_id);
    void playSfx(const QString &key);
    void playImpact(unsigned move_kind);
    void playRoundStart();
    void setPaused(bool paused);
    void setMasterVolume(int percent);
    void setEnabled(bool enabled);
    bool isEnabled() const noexcept { return enabled_; }

private:
    struct SoundEntry { QSoundEffect *effect = nullptr; qreal volume = 0.7; };

    QString resolveAudioRoot() const;
    bool loadManifest(QString *error_out);
    bool loadBank(const QString &path, bool voice_bank, QString *error_out);
    bool loadLooseEffects(QString *error_out);
    bool writePcmWave(const QString &path, const QByteArray &pcm, int rate, int channels) const;
    QSoundEffect *addSound(const QString &key, const QString &path, qreal volume, bool loop = false);
    QSoundEffect *addBankSound(const QString &key, const QByteArray &pcm, int rate, int channels, qreal volume);
    void startMusic(const QString &file_name);
    void tickCrossfade();
    void refreshMusicVolumes();

    QString audio_root_;
    QString menu_track_;
    QStringList battle_playlist_;
    QStringList victory_playlist_;
    QStringList defeat_playlist_;
    int battle_cursor_ = -1;
    int active_deck_ = -1;
    int fade_from_ = -1;
    int fade_to_ = -1;
    int fade_elapsed_ms_ = 0;
    int fade_duration_ms_ = 900;
    qreal music_volume_ = 0.62;
    int voice_volume_percent_ = 55;
    bool enabled_ = true;
    bool paused_ = false;
    std::array<QMediaPlayer, 2> players_{};
    std::array<QAudioOutput, 2> outputs_{};
    QTimer fade_timer_;
    QHash<QString, SoundEntry> sounds_;
    QHash<QString, SoundEntry> voices_;
    std::vector<std::unique_ptr<QSoundEffect>> owned_sounds_;
};

#endif
