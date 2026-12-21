#include "swarm_peer_service.hpp"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>

static QJsonObject validMessage()
{
    QJsonObject profile;
    profile.insert(QStringLiteral("sleep_profile"), QStringLiteral("Quiet"));
    profile.insert(QStringLiteral("chameleon_profile"), QStringLiteral("Studio"));
    profile.insert(QStringLiteral("focus_remaining_seconds"), 900);
    QJsonObject message;
    message.insert(QStringLiteral("schema"), QStringLiteral("dak.mora.swarm.handoff.v1"));
    message.insert(QStringLiteral("message_id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    message.insert(QStringLiteral("created_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    message.insert(QStringLiteral("transport"), QStringLiteral("mutual-tls-one-shot"));
    message.insert(QStringLiteral("profile"), profile);
    return message;
}

int main()
{
    QString error;
    QJsonObject message = validMessage();
    assert(MoraSwarmPeerService::validateHandoff(message, &error));
    assert(error.isEmpty());

    QJsonObject withFiles = message;
    withFiles.insert(QStringLiteral("files"), QJsonArray{QStringLiteral("/etc/passwd")});
    assert(!MoraSwarmPeerService::validateHandoff(withFiles, &error));

    message = validMessage();
    QJsonObject profile = message.value(QStringLiteral("profile")).toObject();
    profile.insert(QStringLiteral("absolute_path"), QStringLiteral("/home/user/private.txt"));
    message.insert(QStringLiteral("profile"), profile);
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    message = validMessage();
    profile = message.value(QStringLiteral("profile")).toObject();
    profile.insert(QStringLiteral("focus_remaining_seconds"), 3601);
    message.insert(QStringLiteral("profile"), profile);
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    message = validMessage();
    profile = message.value(QStringLiteral("profile")).toObject();
    profile.insert(QStringLiteral("sleep_profile"), QStringLiteral("Hibernate system"));
    message.insert(QStringLiteral("profile"), profile);
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    message = validMessage();
    message.insert(QStringLiteral("schema"), QStringLiteral("unknown"));
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    message = validMessage();
    message.insert(QStringLiteral("message_id"), QStringLiteral("not-a-uuid"));
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    message = validMessage();
    message.insert(QStringLiteral("transport"), QStringLiteral("plain-tcp"));
    assert(!MoraSwarmPeerService::validateHandoff(message, &error));

    std::puts("MORA_SWARM_MESSAGE_POLICY:PASS");
    return 0;
}
