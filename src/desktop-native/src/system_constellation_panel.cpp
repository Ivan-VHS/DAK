#include "system_constellation_panel.hpp"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>

namespace {
constexpr qint64 kMaximumRegistryBytes = 1024 * 1024;

QString maturityLabel(const QString &status)
{
    if (status == QStringLiteral("host")) return QStringLiteral("HOST SURFACE");
    if (status == QStringLiteral("partial")) return QStringLiteral("IN PROGRESS");
    if (status == QStringLiteral("primary")) return QStringLiteral("PRIMARY");
    if (status == QStringLiteral("docs")) return QStringLiteral("CONTRACT");
    if (status == QStringLiteral("tool")) return QStringLiteral("TOOLING");
    return QStringLiteral("UNVERIFIED");
}

bool readJsonObject(const QString &path, QJsonObject *object, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error != nullptr) *error = file.errorString();
        return false;
    }
    if (file.size() < 2 || file.size() > kMaximumRegistryBytes) {
        if (error != nullptr) *error = QStringLiteral("File is empty or exceeds the 1 MiB safety limit.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error != nullptr) *error = parseError.errorString();
        return false;
    }
    *object = document.object();
    return true;
}

QFrame *makeCard(const QString &objectName, QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(objectName);
    card->setFrameShape(QFrame::NoFrame);
    return card;
}

QLabel *makeSmallLabel(const QString &text, const QString &objectName, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(objectName);
    label->setWordWrap(true);
    return label;
}

bool safeLocalTarget(const QString &rootPath, const QString &relativePath, QString *targetPath)
{
    if (relativePath.isEmpty() || relativePath.startsWith(QLatin1Char('/')) ||
        relativePath.contains(QChar::Null) || relativePath.contains(QLatin1Char('\\'))) {
        return false;
    }

    const QStringList parts = relativePath.split(QLatin1Char('/'));
    for (const QString &part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") ||
            part == QStringLiteral("..") || part.contains(QLatin1Char(':'))) {
            return false;
        }
    }

    const QString canonicalRoot = QFileInfo(rootPath).canonicalFilePath();
    if (canonicalRoot.isEmpty()) return false;

    const QString candidate = QFileInfo(QDir(canonicalRoot).filePath(relativePath)).canonicalFilePath();
    if (candidate.isEmpty()) return false;

    const QString relative = QDir::fromNativeSeparators(QDir(canonicalRoot).relativeFilePath(candidate));
    if (relative == QStringLiteral("..") || relative.startsWith(QStringLiteral("../")) ||
        QDir::isAbsolutePath(relative)) {
        return false;
    }

    if (targetPath != nullptr) *targetPath = candidate;
    return true;
}

bool safeRepositoryUrl(const QString &repository, const QString &value)
{
    const QUrl url(value);
    const QString expectedPath = QLatin1Char('/') + repository + QStringLiteral(".git");
    return url.isValid() && url.scheme() == QStringLiteral("https") &&
        url.host() == QStringLiteral("github.com") && url.path() == expectedPath &&
        url.userName().isEmpty() && url.password().isEmpty() &&
        url.port(-1) == -1 && url.query().isEmpty() && url.fragment().isEmpty();
}
}

SystemConstellationPanel::SystemConstellationPanel(const QString &repositoryRoot, QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("systemConstellationPanel"));
    setStyleSheet(QStringLiteral(
        "QFrame#constellationNode, QFrame#constellationPeer {"
        "background:#101010;border:1px solid #353535;border-radius:12px;}"
        "QLabel#constellationEyebrow {color:#FFE600;font-size:9px;font-weight:800;letter-spacing:1px;}"
        "QLabel#constellationTitle {color:#FFFFFF;font-size:13px;font-weight:800;}"
        "QLabel#constellationStatus {color:#FFE600;font-size:8px;font-weight:800;}"
        "QLabel#constellationBody {color:#BDBDB5;font-size:10px;}"
        "QLabel#constellationPath {color:#85857E;font-size:9px;font-family:monospace;}"
        "QLabel#constellationArrow {color:#FFE600;font-size:22px;font-weight:800;}"
        "QLabel#constellationEdge {color:#9E9E96;font-size:8px;}"
        "QPushButton#constellationOpen {background:#202020;color:#FFE600;border:1px solid #5A5010;"
        "border-radius:7px;padding:7px 9px;font-size:8px;font-weight:800;}"
        "QPushButton#constellationOpen:hover {background:#FFE600;color:#090909;}"
        "QPushButton#constellationOpen:disabled {color:#696960;border-color:#303030;}"
        "QLabel#constellationNotice {color:#A9A99F;font-size:9px;}"
        "QLabel#constellationPeerName {color:#FFFFFF;font-size:12px;font-weight:800;}"
        "QLabel#constellationPeerMeta {color:#FFE600;font-size:8px;font-weight:700;}"
        "QLabel#constellationPeerBody {color:#AAA99F;font-size:9px;}"
    ));

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 6, 0, 0);
    outer->setSpacing(12);

    QJsonObject graph;
    QString error;
    const QString root = QFileInfo(repositoryRoot).canonicalFilePath();
    if (root.isEmpty() ||
        !readJsonObject(QDir(root).filePath(QStringLiteral("federation/system-constellation.v1.json")),
                        &graph, &error)) {
        auto *warning = makeSmallLabel(
            QStringLiteral("SYSTEM CONSTELLATION UNAVAILABLE · %1").arg(error),
            QStringLiteral("constellationNotice"), this);
        outer->addWidget(warning);
        return;
    }

    if (graph.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.system-constellation.v1") ||
        graph.value(QStringLiteral("version")).toInt() != 1) {
        outer->addWidget(makeSmallLabel(QStringLiteral("SYSTEM CONSTELLATION · Unsupported graph schema."),
                                        QStringLiteral("constellationNotice"), this));
        return;
    }

    const QJsonArray nodes = graph.value(QStringLiteral("core_flow")).toArray();
    const QJsonArray edges = graph.value(QStringLiteral("edges")).toArray();
    const QString registryPath = graph.value(QStringLiteral("peer_registry")).toString();
    QString registryError;
    QJsonObject registry;
    const bool registryLoaded = safeLocalTarget(root, registryPath, nullptr) &&
        readJsonObject(QDir(root).filePath(registryPath), &registry, &registryError) &&
        registry.value(QStringLiteral("schema")).toString() == QStringLiteral("dak.source-portfolio.v4") &&
        registry.value(QStringLiteral("version")).toInt() == 4;

    auto *header = new QHBoxLayout;
    auto *heading = new QVBoxLayout;
    heading->setSpacing(3);
    heading->addWidget(makeSmallLabel(QStringLiteral("SYSTEM GRAPH / PRODUCT COMPOSITION"),
                                      QStringLiteral("constellationEyebrow"), this));
    heading->addWidget(makeSmallLabel(QString::fromUtf8("Единая карта системных слоёв"), QStringLiteral("constellationTitle"), this));
    header->addLayout(heading, 1);
    const QString countText = QStringLiteral("%1 CORE NODES  /  %2 CONTRACT EDGES  /  %3 PEER REPOS")
        .arg(nodes.size()).arg(edges.size())
        .arg(registryLoaded ? registry.value(QStringLiteral("repositories")).toArray().size() : 0);
    header->addWidget(makeSmallLabel(countText, QStringLiteral("constellationPeerMeta"), this), 0, Qt::AlignRight | Qt::AlignVCenter);
    outer->addLayout(header);

    outer->addWidget(makeSmallLabel(
        QStringLiteral("Слева направо: от загрузки платформы до приложений Mora. Статусы — архитектурная зрелость из репозитория, не live-телеметрия."),
        QStringLiteral("constellationNotice"), this));

    auto *flowScroll = new QScrollArea(this);
    flowScroll->setObjectName(QStringLiteral("constellationFlowScroll"));
    flowScroll->setWidgetResizable(false);
    flowScroll->setFrameShape(QFrame::NoFrame);
    flowScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    flowScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *flow = new QWidget;
    auto *flowLayout = new QHBoxLayout(flow);
    flowLayout->setContentsMargins(2, 4, 2, 8);
    flowLayout->setSpacing(8);

    QSet<QString> nodeIds;
    for (const QJsonValue &nodeValue : nodes) {
        if (!nodeValue.isObject()) continue;
        const QJsonObject node = nodeValue.toObject();
        const QString id = node.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || nodeIds.contains(id)) continue;
        nodeIds.insert(id);

        const QString name = node.value(QStringLiteral("name")).toString();
        const QString status = node.value(QStringLiteral("status")).toString();
        const QString path = node.value(QStringLiteral("path")).toString();
        const QString role = node.value(QStringLiteral("role")).toString();
        QString canonicalTarget;
        const bool localAvailable = safeLocalTarget(root, path, &canonicalTarget);

        auto *card = makeCard(QStringLiteral("constellationNode"), flow);
        card->setFixedWidth(196);
        card->setStyleSheet(status == QStringLiteral("partial")
            ? QStringLiteral("QFrame#constellationNode { background:#101010;border:1px solid #353535;border-radius:12px;border-top:3px solid #FFE600; }")
            : QStringLiteral("QFrame#constellationNode { background:#101010;border:1px solid #353535;border-radius:12px;border-top:3px solid #8C8C8C; }"));
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 12, 12, 10);
        cardLayout->setSpacing(7);
        cardLayout->addWidget(makeSmallLabel(QStringLiteral("LAYER / %1").arg(nodeIds.size(), 2, 10, QLatin1Char('0')),
                                             QStringLiteral("constellationEyebrow"), card));
        cardLayout->addWidget(makeSmallLabel(name, QStringLiteral("constellationTitle"), card));
        cardLayout->addWidget(makeSmallLabel(maturityLabel(status), QStringLiteral("constellationStatus"), card));
        cardLayout->addWidget(makeSmallLabel(role, QStringLiteral("constellationBody"), card), 1);
        cardLayout->addWidget(makeSmallLabel(path, QStringLiteral("constellationPath"), card));
        auto *open = new QPushButton(QStringLiteral("OPEN LOCAL SOURCE"), card);
        open->setObjectName(QStringLiteral("constellationOpen"));
        open->setEnabled(localAvailable);
        open->setToolTip(localAvailable ? QStringLiteral("Открыть путь внутри корня DAK") :
                                         QStringLiteral("Локальный исходник отсутствует или путь не прошёл проверку"));
        connect(open, &QPushButton::clicked, this, [root, path] {
            QString target;
            if (safeLocalTarget(root, path, &target)) {
                QDesktopServices::openUrl(QUrl::fromLocalFile(target));
            }
        });
        cardLayout->addWidget(open);
        flowLayout->addWidget(card);

        if (nodeIds.size() < nodes.size()) {
            QString edgeLabel;
            for (const QJsonValue &edgeValue : edges) {
                const QJsonObject edge = edgeValue.toObject();
                if (edge.value(QStringLiteral("from")).toString() == id) {
                    edgeLabel = edge.value(QStringLiteral("label")).toString();
                    break;
                }
            }
            auto *connector = new QWidget(flow);
            connector->setFixedWidth(64);
            auto *connectorLayout = new QVBoxLayout(connector);
            connectorLayout->setContentsMargins(0, 0, 0, 0);
            connectorLayout->addStretch(1);
            connectorLayout->addWidget(makeSmallLabel(QStringLiteral("→"), QStringLiteral("constellationArrow"), connector), 0, Qt::AlignHCenter);
            connectorLayout->addWidget(makeSmallLabel(edgeLabel, QStringLiteral("constellationEdge"), connector), 0, Qt::AlignHCenter);
            connectorLayout->addStretch(1);
            flowLayout->addWidget(connector);
        }
    }

    flow->adjustSize();
    flow->setMinimumSize(flow->sizeHint());
    flowScroll->setWidget(flow);
    flowScroll->setMinimumHeight(230);
    outer->addWidget(flowScroll);

    auto *peerHeader = new QHBoxLayout;
    peerHeader->addWidget(makeSmallLabel(QStringLiteral("CONNECTED WORKBENCHES / PINNED SOURCES"),
                                         QStringLiteral("constellationEyebrow"), this));
    peerHeader->addStretch(1);
    peerHeader->addWidget(makeSmallLabel(
        QStringLiteral("REFERENCE ONLY · NO AUTO-BUILD / NO AUTO-EXECUTE"),
        QStringLiteral("constellationPeerMeta"), this));
    outer->addLayout(peerHeader);

    if (!registryLoaded) {
        outer->addWidget(makeSmallLabel(
            QStringLiteral("Peer registry unavailable: %1").arg(registryError),
            QStringLiteral("constellationNotice"), this));
        return;
    }

    const QJsonArray repositories = registry.value(QStringLiteral("repositories")).toArray();
    auto *peerGridHost = new QWidget(this);
    auto *peerGrid = new QGridLayout(peerGridHost);
    peerGrid->setContentsMargins(0, 0, 0, 0);
    peerGrid->setSpacing(9);

    int index = 0;
    for (const QJsonValue &repositoryValue : repositories) {
        if (!repositoryValue.isObject()) continue;
        const QJsonObject repository = repositoryValue.toObject();
        const QString fullName = repository.value(QStringLiteral("repository")).toString();
        const QString url = repository.value(QStringLiteral("url")).toString();
        if (fullName.isEmpty() || !safeRepositoryUrl(fullName, url)) continue;

        auto *card = makeCard(QStringLiteral("constellationPeer"), peerGridHost);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 10, 12, 10);
        cardLayout->setSpacing(5);
        cardLayout->addWidget(makeSmallLabel(fullName, QStringLiteral("constellationPeerName"), card));
        cardLayout->addWidget(makeSmallLabel(repository.value(QStringLiteral("domain")).toString().toUpper(),
                                             QStringLiteral("constellationPeerMeta"), card));
        const QString commit = repository.value(QStringLiteral("pinned_commit")).toString();
        cardLayout->addWidget(makeSmallLabel(
            QStringLiteral("PIN · %1").arg(commit.left(12)),
            QStringLiteral("constellationPath"), card));
        cardLayout->addWidget(makeSmallLabel(repository.value(QStringLiteral("runtime_boundary")).toString(),
                                             QStringLiteral("constellationPeerBody"), card), 1);
        auto *open = new QPushButton(QStringLiteral("OPEN REPOSITORY ↗"), card);
        open->setObjectName(QStringLiteral("constellationOpen"));
        connect(open, &QPushButton::clicked, this, [url] {
            const QUrl target(url);
            if (target.isValid() && target.scheme() == QStringLiteral("https") &&
                target.host() == QStringLiteral("github.com")) {
                QDesktopServices::openUrl(target);
            }
        });
        cardLayout->addWidget(open);
        peerGrid->addWidget(card, index / 4, index % 4);
        ++index;
    }

    outer->addWidget(peerGridHost);
    outer->addWidget(makeSmallLabel(
        QStringLiteral("Наличие репозитория в портфеле подтверждает только закреплённую ссылку и происхождение. "
                       "Kernel loading, сборка и запуск выполняются только отдельными проверенными путями."),
        QStringLiteral("constellationNotice"), this));
}
