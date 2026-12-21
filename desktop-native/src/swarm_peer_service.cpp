#include "swarm_peer_service.hpp"

#include <QAbstractSocket>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QStringList>
#include <QJsonDocument>
#include <QJsonValue>
#include <QSet>
#include <QSsl>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUuid>
#include <QtEndian>

#include <algorithm>
#include <cmath>

#ifdef Q_OS_UNIX
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
constexpr quint32 kMaximumFrameBytes = 16u * 1024u;
constexpr int kHandshakeTimeoutMs = 7000;
constexpr int kNetworkTimeoutMs = 5000;

struct TlsIdentity {
    QSslCertificate certificate;
    QSslKey privateKey;
    QSslCertificate pinnedPeer;
    QByteArray peerFingerprint;
    QSslConfiguration configuration;
};

bool readBoundedRegularFile(const QString &path, qint64 maximumBytes,
    QByteArray *contents, QString *error)
{
    const QFileInfo info(path);
    if (!contents || path.isEmpty() || !info.exists() || !info.isFile() || info.isSymLink()) {
        if (error) *error = QStringLiteral("Certificate material must be an existing regular file, not a symbolic link.");
        return false;
    }
    if (info.size() <= 0 || info.size() > maximumBytes) {
        if (error) *error = QStringLiteral("Certificate material exceeds its file-size limit.");
        return false;
    }
#ifdef Q_OS_UNIX
    if (info.ownerId() != static_cast<uint>(::getuid())) {
        if (error) *error = QStringLiteral("Certificate material must be owned by the current user.");
        return false;
    }
#endif
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray bytes = file.read(maximumBytes + 1);
    if (file.error() != QFileDevice::NoError || bytes.size() != info.size() || bytes.size() > maximumBytes) {
        if (error) *error = QStringLiteral("Certificate material changed during read.");
        return false;
    }
    *contents = bytes;
    return true;
}

bool loadIdentity(const QString &certificatePath, const QString &privateKeyPath,
    const QString &peerCertificatePath, TlsIdentity *identity, QString *error)
{
    if (!identity) {
        if (error) *error = QStringLiteral("Missing TLS identity output.");
        return false;
    }

    QByteArray certificateBytes, keyBytes, peerBytes;
    if (!readBoundedRegularFile(certificatePath, 128 * 1024, &certificateBytes, error) ||
        !readBoundedRegularFile(privateKeyPath, 128 * 1024, &keyBytes, error) ||
        !readBoundedRegularFile(peerCertificatePath, 128 * 1024, &peerBytes, error)) return false;

#ifdef Q_OS_UNIX
    const QFileInfo keyInfo(privateKeyPath);
    const QFileDevice::Permissions keyPermissions = keyInfo.permissions();
    const QFileDevice::Permissions forbiddenPermissions =
        QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup |
        QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther |
        QFileDevice::ExeOwner;
    if ((keyPermissions & QFileDevice::ReadOwner) == 0 ||
        (keyPermissions & forbiddenPermissions) != QFileDevice::Permissions{}) {
        if (error) *error = QStringLiteral("Private key file must be owner-readable only (mode 0600 or stricter).");
        return false;
    }
#endif

    const QSslCertificate certificate(certificateBytes, QSsl::Pem);
    if (certificate.isNull() || !certificate.isValid()) {
        if (error) *error = QStringLiteral("Local TLS certificate is malformed, expired or not yet valid.");
        return false;
    }

    QSslKey privateKey(keyBytes, QSsl::Rsa, QSsl::Pem, QSsl::PrivateKey);
    if (privateKey.isNull())
        privateKey = QSslKey(keyBytes, QSsl::Ec, QSsl::Pem, QSsl::PrivateKey);
    if (privateKey.isNull()) {
        if (error) *error = QStringLiteral("Private key must be an unencrypted PEM RSA or EC key.");
        return false;
    }

    const QSslCertificate peerCertificate(peerBytes, QSsl::Pem);
    if (peerCertificate.isNull() || !peerCertificate.isValid()) {
        if (error) *error = QStringLiteral("Pinned peer certificate is malformed, expired or not yet valid.");
        return false;
    }

    const QByteArray fingerprint = peerCertificate.digest(QCryptographicHash::Sha256).toHex().toLower();
    if (fingerprint.size() != 64) {
        if (error) *error = QStringLiteral("Could not calculate the peer certificate SHA-256 fingerprint.");
        return false;
    }

    QSslConfiguration configuration = QSslConfiguration::defaultConfiguration();
    configuration.setProtocol(QSsl::TlsV1_2OrLater);
    configuration.setLocalCertificate(certificate);
    configuration.setPrivateKey(privateKey);
    configuration.setCaCertificates({peerCertificate});
    configuration.setPeerVerifyMode(QSslSocket::VerifyPeer);
    configuration.setPeerVerifyDepth(2);

    identity->certificate = certificate;
    identity->privateKey = privateKey;
    identity->pinnedPeer = peerCertificate;
    identity->peerFingerprint = fingerprint;
    identity->configuration = configuration;
    return true;
}

bool exactKeys(const QJsonObject &object, const QStringList &required)
{
    if (object.size() != required.size()) return false;
    for (const QString &key : required)
        if (!object.contains(key)) return false;
    return true;
}

QByteArray makeFrame(const QByteArray &json)
{
    if (json.isEmpty() || static_cast<quint64>(json.size()) > kMaximumFrameBytes) return {};
    QByteArray frame(4, '\0');
    qToBigEndian<quint32>(static_cast<quint32>(json.size()),
        reinterpret_cast<uchar *>(frame.data()));
    frame.append(json);
    return frame;
}

bool decodeFrame(const QByteArray &bytes, QJsonObject *object, QString *error)
{
    if (!object || bytes.size() < 4) {
        if (error) *error = QStringLiteral("Peer response does not contain a complete frame header.");
        return false;
    }
    const quint32 length = qFromBigEndian<quint32>(
        reinterpret_cast<const uchar *>(bytes.constData()));
    if (length == 0u || length > kMaximumFrameBytes ||
        static_cast<quint64>(bytes.size()) != static_cast<quint64>(length) + 4u) {
        if (error) *error = QStringLiteral("Peer frame length is invalid or exceeds 16 KiB.");
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(bytes.mid(4), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("Peer sent invalid JSON.");
        return false;
    }
    *object = document.object();
    return true;
}

bool fingerprintMatches(const QSslSocket *socket, const QByteArray &expected)
{
    if (!socket || expected.size() != 64) return false;
    const QSslCertificate certificate = socket->peerCertificate();
    if (certificate.isNull() || !certificate.isValid()) return false;
    return certificate.digest(QCryptographicHash::Sha256).toHex().toLower() == expected;
}

QString sslErrorText(const QList<QSslError> &errors)
{
    QStringList messages;
    for (const QSslError &error : errors) messages.push_back(error.errorString());
    return messages.join(QStringLiteral("; "));
}
}

class MoraSwarmPeerService::Listener final : public QTcpServer {
public:
    Listener(MoraSwarmPeerService *owner, const TlsIdentity &identity)
        : QTcpServer(owner), owner_(owner), configuration_(identity.configuration),
          pinnedFingerprint_(identity.peerFingerprint)
    {
    }

protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        if (sockets_.size() >= 4) {
            QTcpSocket reject;
            (void)reject.setSocketDescriptor(socketDescriptor);
            reject.abort();
            return;
        }

        auto *socket = new QSslSocket(this);
        if (!socket->setSocketDescriptor(socketDescriptor)) {
            socket->deleteLater();
            return;
        }
        socket->setSslConfiguration(configuration_);
        socket->setPeerVerifyMode(QSslSocket::VerifyPeer);
        sockets_.insert(socket);
        buffers_.insert(socket, {});

        connect(socket, &QSslSocket::sslErrors, socket,
            [socket](const QList<QSslError> &) { socket->abort(); });
        connect(socket, &QSslSocket::encrypted, this, [this, socket] {
            if (!fingerprintMatches(socket, pinnedFingerprint_)) {
                if (owner_) emit owner_->statusChanged(QStringLiteral("Swarm rejected a peer whose certificate fingerprint did not match the pin."));
                socket->abort();
                return;
            }
            verified_.insert(socket);
            if (owner_) emit owner_->statusChanged(QStringLiteral("Swarm accepted an authenticated, certificate-pinned TLS peer."));
        });
        connect(socket, &QSslSocket::readyRead, this, [this, socket] {
            if (!verified_.contains(socket)) {
                socket->abort();
                return;
            }
            QByteArray &buffer = buffers_[socket];
            buffer.append(socket->readAll());
            if (buffer.size() > static_cast<qsizetype>(kMaximumFrameBytes + 4u)) {
                socket->abort();
                return;
            }
            if (buffer.size() < 4) return;
            const quint32 length = qFromBigEndian<quint32>(
                reinterpret_cast<const uchar *>(buffer.constData()));
            if (length == 0u || length > kMaximumFrameBytes) {
                socket->abort();
                return;
            }
            if (buffer.size() < static_cast<qsizetype>(length + 4u)) return;
            if (buffer.size() != static_cast<qsizetype>(length + 4u)) {
                socket->abort();
                return;
            }

            QJsonObject message;
            QString validationError;
            if (!decodeFrame(buffer, &message, &validationError) ||
                !MoraSwarmPeerService::validateHandoff(message, &validationError)) {
                if (owner_) emit owner_->statusChanged(QStringLiteral("Swarm rejected a malformed or out-of-policy handoff: %1").arg(validationError));
                socket->abort();
                return;
            }
            const bool accepted = owner_ && owner_->receiveValidatedHandoff(message);
            if (!accepted) {
                socket->abort();
                return;
            }

            QJsonObject acknowledgement;
            acknowledgement.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.swarm.ack.v1"));
            acknowledgement.insert(QStringLiteral("accepted"), true);
            const QByteArray frame = makeFrame(QJsonDocument(acknowledgement).toJson(QJsonDocument::Compact));
            if (frame.isEmpty() || socket->write(frame) != frame.size()) {
                socket->abort();
                return;
            }
            socket->flush();
            socket->disconnectFromHost();
        });
        QTimer::singleShot(10000, socket, [this, socket] {
            if (sockets_.contains(socket) && verified_.contains(socket)) socket->abort();
        });
        connect(socket, &QSslSocket::disconnected, this, [this, socket] {
            sockets_.remove(socket);
            verified_.remove(socket);
            buffers_.remove(socket);
            socket->deleteLater();
        });
        QTimer::singleShot(kHandshakeTimeoutMs, socket, [this, socket] {
            if (sockets_.contains(socket) && !verified_.contains(socket)) socket->abort();
        });
        socket->startServerEncryption();
    }

private:
    MoraSwarmPeerService *owner_ = nullptr;
    QSslConfiguration configuration_;
    QByteArray pinnedFingerprint_;
    QSet<QSslSocket *> sockets_;
    QSet<QSslSocket *> verified_;
    QHash<QSslSocket *, QByteArray> buffers_;
};

MoraSwarmPeerService::MoraSwarmPeerService(QObject *parent)
    : QObject(parent)
{
}

MoraSwarmPeerService::~MoraSwarmPeerService()
{
    stopListening();
}

bool MoraSwarmPeerService::validateHandoff(const QJsonObject &message, QString *error)
{
    const QStringList rootKeys{
        QStringLiteral("schema"), QStringLiteral("message_id"),
        QStringLiteral("created_at"), QStringLiteral("transport"),
        QStringLiteral("profile")
    };
    if (!exactKeys(message, rootKeys) ||
        message.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.swarm.handoff.v1") ||
        message.value(QStringLiteral("transport")).toString() != QStringLiteral("mutual-tls-one-shot") ||
        !message.value(QStringLiteral("profile")).isObject()) {
        if (error) *error = QStringLiteral("Unsupported handoff schema or unexpected root fields.");
        return false;
    }

    const QDateTime createdAt = QDateTime::fromString(
        message.value(QStringLiteral("created_at")).toString(), Qt::ISODateWithMs);
    if (QUuid(message.value(QStringLiteral("message_id")).toString()).isNull() ||
        !createdAt.isValid() ||
        qAbs(createdAt.secsTo(QDateTime::currentDateTimeUtc())) > 24 * 60 * 60) {
        if (error) *error = QStringLiteral("Message ID or timestamp is invalid, stale or too far in the future.");
        return false;
    }

    const QJsonObject profile = message.value(QStringLiteral("profile")).toObject();
    const QStringList profileKeys{
        QStringLiteral("sleep_profile"), QStringLiteral("chameleon_profile"),
        QStringLiteral("focus_remaining_seconds")
    };
    if (!exactKeys(profile, profileKeys)) {
        if (error) *error = QStringLiteral("Profile contains an unsupported field.");
        return false;
    }
    const QString sleep = profile.value(QStringLiteral("sleep_profile")).toString();
    const QString chameleon = profile.value(QStringLiteral("chameleon_profile")).toString();
    const QJsonValue focus = profile.value(QStringLiteral("focus_remaining_seconds"));
    if ((sleep != QStringLiteral("Awake") && sleep != QStringLiteral("Quiet") &&
         sleep != QStringLiteral("Deep Focus")) ||
        (chameleon != QStringLiteral("Studio") && chameleon != QStringLiteral("Focus") &&
         chameleon != QStringLiteral("Presentation")) ||
        !focus.isDouble() || !std::isfinite(focus.toDouble()) ||
        focus.toDouble() < 0.0 || focus.toDouble() > 3600.0) {
        if (error) *error = QStringLiteral("Profile values are outside their allowed set.");
        return false;
    }
    return true;
}

bool MoraSwarmPeerService::startListening(const QString &certificatePath,
    const QString &privateKeyPath, const QString &pinnedPeerCertificatePath,
    quint16 port, QString *error)
{
    if (listener_) {
        if (error) *error = QStringLiteral("Swarm listener is already active.");
        return false;
    }
    if (port == 0u) {
        if (error) *error = QStringLiteral("Choose a non-zero TCP port.");
        return false;
    }

    TlsIdentity identity;
    if (!loadIdentity(certificatePath, privateKeyPath, pinnedPeerCertificatePath, &identity, error))
        return false;
    if (!QSslSocket::supportsSsl()) {
        if (error) *error = QStringLiteral("Qt TLS backend is unavailable.");
        return false;
    }

    auto *listener = new Listener(this, identity);
    if (!listener->listen(QHostAddress::AnyIPv4, port)) {
        if (error) *error = listener->errorString();
        delete listener;
        return false;
    }
    listener_ = listener;
    emit statusChanged(QStringLiteral("Swarm listener active on TCP %1. Only the pinned mutual-TLS peer can exchange metadata.")
        .arg(listener_->serverPort()));
    return true;
}

void MoraSwarmPeerService::stopListening()
{
    if (!listener_) return;
    listener_->close();
    delete listener_;
    listener_ = nullptr;
    emit statusChanged(QStringLiteral("Swarm listener stopped."));
}

bool MoraSwarmPeerService::isListening() const
{
    return listener_ && listener_->isListening();
}

quint16 MoraSwarmPeerService::listeningPort() const
{
    return listener_ ? listener_->serverPort() : 0u;
}

bool MoraSwarmPeerService::sendHandoff(const QString &host, quint16 port,
    const QString &certificatePath, const QString &privateKeyPath,
    const QString &pinnedPeerCertificatePath, const QJsonObject &message, QString *error)
{
    if (host.trimmed().isEmpty() || port == 0u ||
        !validateHandoff(message, error)) {
        if (error && error->isEmpty()) *error = QStringLiteral("Peer address or handoff data is invalid.");
        return false;
    }

    TlsIdentity identity;
    if (!loadIdentity(certificatePath, privateKeyPath, pinnedPeerCertificatePath, &identity, error))
        return false;
    if (!QSslSocket::supportsSsl()) {
        if (error) *error = QStringLiteral("Qt TLS backend is unavailable.");
        return false;
    }

    QSslSocket socket;
    socket.setSslConfiguration(identity.configuration);
    socket.setPeerVerifyMode(QSslSocket::VerifyPeer);
    socket.setPeerVerifyName(host);
    connect(&socket, &QSslSocket::sslErrors, &socket,
        [&socket](const QList<QSslError> &) { socket.abort(); });
    socket.connectToHostEncrypted(host, port);
    if (!socket.waitForEncrypted(kNetworkTimeoutMs)) {
        if (error) *error = QStringLiteral("Mutual TLS connection failed: %1").arg(socket.errorString());
        socket.abort();
        return false;
    }
    if (!fingerprintMatches(&socket, identity.peerFingerprint)) {
        if (error) *error = QStringLiteral("Remote certificate did not match the manually pinned SHA-256 fingerprint.");
        socket.abort();
        return false;
    }

    const QByteArray body = QJsonDocument(message).toJson(QJsonDocument::Compact);
    const QByteArray frame = makeFrame(body);
    if (frame.isEmpty() || socket.write(frame) != frame.size() ||
        !socket.waitForBytesWritten(kNetworkTimeoutMs)) {
        if (error) *error = QStringLiteral("Could not send the bounded handoff frame.");
        socket.abort();
        return false;
    }

    QByteArray response;
    while (response.size() < static_cast<qsizetype>(kMaximumFrameBytes + 4u)) {
        if (socket.bytesAvailable() == 0 && !socket.waitForReadyRead(kNetworkTimeoutMs)) break;
        response += socket.readAll();
        /* The frame is length-prefixed; stop once its full declared size arrives. */
        if (response.size() >= 4) {
            const quint32 expected = qFromBigEndian<quint32>(
                reinterpret_cast<const uchar *>(response.constData()));
            if (expected == 0u || expected > kMaximumFrameBytes) break;
            if (response.size() >= static_cast<qsizetype>(expected + 4u)) break;
        }
    }

    QJsonObject acknowledgement;
    QString decodeError;
    if (!decodeFrame(response, &acknowledgement, &decodeError) ||
        !exactKeys(acknowledgement, {QStringLiteral("schema"), QStringLiteral("accepted")}) ||
        acknowledgement.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.mora.swarm.ack.v1") ||
        acknowledgement.value(QStringLiteral("accepted")).toBool() != true) {
        if (error) *error = decodeError.isEmpty()
            ? QStringLiteral("Peer did not acknowledge the handoff.") : decodeError;
        socket.abort();
        return false;
    }
    socket.disconnectFromHost();
    emit statusChanged(QStringLiteral("One metadata-only handoff was acknowledged by the certificate-pinned peer."));
    return true;
}

bool MoraSwarmPeerService::receiveValidatedHandoff(const QJsonObject &message)
{
    const QString messageId = message.value(QStringLiteral("message_id")).toString();
    if (messageId.isEmpty() || receivedMessageIds_.contains(messageId)) {
        emit statusChanged(QStringLiteral("Swarm rejected a duplicate handoff message ID."));
        return false;
    }
    if (receivedMessageIds_.size() >= 256) receivedMessageIds_.erase(receivedMessageIds_.begin());
    receivedMessageIds_.insert(messageId);
    emit handoffReceived(message);
    return true;
}

