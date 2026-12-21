#pragma once

#include <QObject>
#include <QSet>
#include <QJsonObject>
#include <QString>
#include <QtGlobal>

class QTcpServer;

class MoraSwarmPeerService final : public QObject {
    Q_OBJECT
public:
    explicit MoraSwarmPeerService(QObject *parent = nullptr);
    ~MoraSwarmPeerService() override;

    bool startListening(const QString &certificatePath,
        const QString &privateKeyPath,
        const QString &pinnedPeerCertificatePath,
        quint16 port,
        QString *error = nullptr);
    void stopListening();
    bool isListening() const;
    quint16 listeningPort() const;

    bool sendHandoff(const QString &host, quint16 port,
        const QString &certificatePath,
        const QString &privateKeyPath,
        const QString &pinnedPeerCertificatePath,
        const QJsonObject &message,
        QString *error = nullptr);

    static bool validateHandoff(const QJsonObject &message, QString *error = nullptr);

signals:
    void handoffReceived(const QJsonObject &message);
    void statusChanged(const QString &status);

private:
    class Listener;
    Listener *listener_ = nullptr;
    QSet<QString> receivedMessageIds_;

    bool receiveValidatedHandoff(const QJsonObject &message);
};

