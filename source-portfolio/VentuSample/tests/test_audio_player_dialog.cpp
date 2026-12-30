#include "audio_player_dialog.hpp"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QListWidget>
#include <QTemporaryDir>

#include <cassert>

static bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) &&
           file.write(contents) == contents.size();
}

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    QTemporaryDir temporary;
    assert(temporary.isValid());

    const QString audioDirectory = temporary.filePath(QStringLiteral("audio"));
    assert(QDir().mkpath(audioDirectory));
    const QString first = QDir(audioDirectory).filePath(QStringLiteral("first take.wav"));
    const QString second = QDir(audioDirectory).filePath(QStringLiteral("second.mp3"));
    const QString unsupported = QDir(audioDirectory).filePath(QStringLiteral("notes.txt"));
    assert(writeFile(first, QByteArray("not decoded in this queue-only test")));
    assert(writeFile(second, QByteArray("not decoded in this queue-only test")));
    assert(writeFile(unsupported, QByteArray("plain text")));

    ventu::AudioPlayerDialog player;
    assert(player.addFiles({first, second, unsupported, first}) == 2);
    const QStringList queued = player.queuedFiles();
    assert(queued.size() == 2);
    assert(QFileInfo(queued[0]).fileName() == QStringLiteral("first take.wav"));
    assert(QFileInfo(queued[1]).fileName() == QStringLiteral("second.mp3"));

    const QString playlistPath = temporary.filePath(QStringLiteral("test-list.m3u"));
    QString error;
    assert(player.savePlaylistToFile(playlistPath, &error));
    player.clearQueue();
    assert(player.queuedFiles().isEmpty());
    assert(player.loadPlaylistFromFile(playlistPath, &error));
    assert(player.queuedFiles() == queued);

    const QString remotePlaylist = temporary.filePath(QStringLiteral("remote.m3u"));
    assert(writeFile(remotePlaylist,
        QByteArray("#EXTM3U\nhttps://example.invalid/track.mp3\n")));
    const QStringList beforeRemoteLoad = player.queuedFiles();
    assert(!player.loadPlaylistFromFile(remotePlaylist, &error));
    assert(player.queuedFiles() == beforeRemoteLoad);

    auto* queue = player.findChild<QListWidget*>(QStringLiteral("audioPlayerQueue"));
    assert(queue != nullptr);
    auto* outputDevices = player.findChild<QComboBox*>(QStringLiteral("audioOutputDevice"));
    assert(outputDevices != nullptr && outputDevices->count() >= 1);
    queue->setCurrentRow(0);
    player.removeSelectedTrack();
    assert(player.queuedFiles().size() == 1);
    player.clearQueue();
    assert(player.queuedFiles().isEmpty());

    QStringList largeQueue;
    largeQueue.reserve(513);
    for (int index = 0; index < 513; ++index) {
        const QString path = QDir(audioDirectory).filePath(
            QStringLiteral("track-%1.wav").arg(index, 3, 10, QLatin1Char('0')));
        assert(writeFile(path, QByteArray("queue capacity fixture")));
        largeQueue.push_back(path);
    }
    assert(player.addFiles(largeQueue) == 512);
    assert(player.queuedFiles().size() == 512);
    assert(player.addFiles({first}) == 0);

    return 0;
}
