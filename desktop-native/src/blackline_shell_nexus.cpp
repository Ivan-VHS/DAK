#include "blackline_shell.hpp"
#include "blackline_shell_helpers.hpp"

#include <QBrush>
#include <QColor>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineF>
#include <QMap>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QRegularExpression>
#include <QSet>
#include <QVBoxLayout>
#include <QUrl>
#include <QWidget>

using namespace blackline_ui;

namespace {
constexpr qint64 kMaximumNexusBytes = 256 * 1024;
constexpr int kGridColumns = 4;
constexpr int kGridRows = 3;
constexpr int kNodeWidth = 216;
constexpr int kNodeHeight = 92;
constexpr int kColumnStride = 260;
constexpr int kRowStride = 154;

QString connectionStateLabel(const QString &state)
{
    if (state == QStringLiteral("integrated_adapter")) return QStringLiteral("ADAPTER");
    if (state == QStringLiteral("read_only")) return QStringLiteral("READ ONLY");
    if (state == QStringLiteral("optional")) return QStringLiteral("OPTIONAL");
    if (state == QStringLiteral("host_adapter")) return QStringLiteral("HOST ADAPTER");
    if (state == QStringLiteral("documented")) return QStringLiteral("DOCUMENTED");
    return QStringLiteral("UNKNOWN");
}

QColor connectionColor(const QString &state)
{
    if (state == QStringLiteral("integrated_adapter")) return QColor(QStringLiteral("#FFD600"));
    if (state == QStringLiteral("read_only")) return QColor(QStringLiteral("#7DB7A5"));
    if (state == QStringLiteral("optional")) return QColor(QStringLiteral("#76A9D7"));
    if (state == QStringLiteral("host_adapter")) return QColor(QStringLiteral("#B59AE8"));
    return QColor(QStringLiteral("#777777"));
}

bool trustedRepository(const QString &repository)
{
    static const QRegularExpression pattern(QStringLiteral("^Ivan-VHS/[A-Za-z0-9_.-]+$"));
    return pattern.match(repository).hasMatch();
}

bool supportedConnectionState(const QString &state)
{
    return state == QStringLiteral("integrated_adapter")
        || state == QStringLiteral("read_only")
        || state == QStringLiteral("optional")
        || state == QStringLiteral("host_adapter")
        || state == QStringLiteral("documented");
}

QWidget *nexusErrorPage(const QString &message)
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(makeEyebrow(QStringLiteral("NEXUS // MANIFEST UNAVAILABLE"), page));
    layout->addWidget(makeHeading(QStringLiteral("НЕ УДАЛОСЬ ПРОЧИТАТЬ КАРТУ ПРОЕКТОВ"), page));
    auto *panel = makePanel(QStringLiteral("ПРОВЕРКА КОНТРАКТА"), page);
    auto *panelLayout = qobject_cast<QVBoxLayout *>(panel->layout());
    panelLayout->addWidget(makeValue(message, panel));
    panelLayout->addWidget(makeValue(
        QStringLiteral("Проверь ecosystem/nexus.v1.json и запусти python tools/validate_nexus.py."),
        panel));
    layout->addWidget(panel);
    layout->addStretch(1);
    return page;
}
} // namespace

QWidget *BlacklineShellWindow::buildNexusPage()
{
    const QString manifestPath = QDir(catalog_.rootPath()).filePath(
        QStringLiteral("ecosystem/nexus.v1.json"));
    QFile file(manifestPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return nexusErrorPage(QStringLiteral("Не удалось открыть манифест: %1").arg(file.errorString()));
    }
    if (file.size() < 2 || file.size() > kMaximumNexusBytes) {
        return nexusErrorPage(QStringLiteral("Манифест пуст или превышает лимит 256 КиБ."));
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return nexusErrorPage(QStringLiteral("Некорректный JSON: %1").arg(parseError.errorString()));
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() != QStringLiteral("ivhs.mora-nexus.v1")) {
        return nexusErrorPage(QStringLiteral("Неизвестная версия схемы Mora Nexus."));
    }
    const QJsonObject system = root.value(QStringLiteral("system")).toObject();
    const QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
    const QJsonArray connections = root.value(QStringLiteral("connections")).toArray();
    if (system.value(QStringLiteral("name")).toString() != QStringLiteral("DAK")
        || projects.isEmpty() || projects.size() > 32 || connections.size() > 128) {
        return nexusErrorPage(QStringLiteral("Манифест не прошёл проверку базовых ограничений."));
    }

    QSet<QString> projectIds;
    QSet<QString> occupiedCells;
    QMap<QString, QRectF> nodeRects;
    for (const QJsonValue &value : projects) {
        if (!value.isObject()) {
            return nexusErrorPage(QStringLiteral("Список проектов содержит некорректную запись."));
        }
        const QJsonObject project = value.toObject();
        const QString id = project.value(QStringLiteral("id")).toString();
        const QString name = project.value(QStringLiteral("name")).toString();
        const QString repository = project.value(QStringLiteral("repository")).toString();
        const QJsonObject grid = project.value(QStringLiteral("layout")).toObject();
        const int x = grid.value(QStringLiteral("x")).toInt(-1);
        const int y = grid.value(QStringLiteral("y")).toInt(-1);
        if (id.isEmpty() || name.isEmpty() || !trustedRepository(repository)
            || projectIds.contains(id) || x < 0 || x >= kGridColumns || y < 0 || y >= kGridRows) {
            return nexusErrorPage(QStringLiteral("Проект содержит повторный ID, небезопасный репозиторий или неверную позицию."));
        }
        const QString cell = QStringLiteral("%1:%2").arg(x).arg(y);
        if (occupiedCells.contains(cell)) {
            return nexusErrorPage(QStringLiteral("Две карточки проекта занимают одну позицию графа."));
        }
        occupiedCells.insert(cell);
        projectIds.insert(id);
        nodeRects.insert(id, QRectF(x * kColumnStride, y * kRowStride, kNodeWidth, kNodeHeight));
    }

    for (const QJsonValue &value : connections) {
        if (!value.isObject()) {
            return nexusErrorPage(QStringLiteral("Список связей содержит некорректную запись."));
        }
        const QJsonObject connection = value.toObject();
        const QString source = connection.value(QStringLiteral("from")).toString();
        const QString target = connection.value(QStringLiteral("to")).toString();
        const QString state = connection.value(QStringLiteral("state")).toString();
        if (!projectIds.contains(source) || !projectIds.contains(target) || source == target
            || !supportedConnectionState(state)) {
            return nexusErrorPage(QStringLiteral("Связь содержит неизвестный узел или статус."));
        }
    }

    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(12);
    layout->addWidget(makeEyebrow(QStringLiteral("11 // MORA NEXUS · PROJECT FABRIC"), page));
    layout->addWidget(makeHeading(QStringLiteral("ЕДИНАЯ КАРТА СИСТЕМЫ"), page));

    auto *summary = makePanel(QStringLiteral("ONE PORTFOLIO · CLEAR OWNERSHIP"), page);
    auto *summaryRow = new QHBoxLayout;
    summaryRow->addWidget(makeValue(QStringLiteral("%1 PROJECTS").arg(projects.size()), summary));
    summaryRow->addWidget(makeValue(QStringLiteral("%1 DECLARED LINKS").arg(connections.size()), summary));
    summaryRow->addWidget(makeValue(QStringLiteral("VERSION %1").arg(root.value(QStringLiteral("version")).toString()), summary));
    summaryRow->addStretch(1);
    qobject_cast<QVBoxLayout *>(summary->layout())->addLayout(summaryRow);
    auto *truth = new QLabel(
        QStringLiteral("Манифестная карта архитектуры · не live telemetry и не обещание запущенных сервисов."),
        summary);
    truth->setObjectName(QStringLiteral("mutedText"));
    truth->setWordWrap(true);
    qobject_cast<QVBoxLayout *>(summary->layout())->addWidget(truth);
    layout->addWidget(summary);

    auto *graphPanel = makePanel(QStringLiteral("SYSTEM GRAPH / CONTRACT EDGES"), page);
    auto *graphLayout = qobject_cast<QVBoxLayout *>(graphPanel->layout());
    auto *view = new QGraphicsView(graphPanel);
    auto *scene = new QGraphicsScene(view);
    view->setScene(scene);
    view->setMinimumHeight(340);
    view->setMaximumHeight(460);
    view->setRenderHint(QPainter::Antialiasing, true);
    view->setBackgroundBrush(QColor(QStringLiteral("#090A0B")));
    view->setStyleSheet(QStringLiteral("QGraphicsView { border:1px solid #3A3A3A; border-radius:10px; }"));
    scene->setSceneRect(0, 0, kGridColumns * kColumnStride + 8, kGridRows * kRowStride + 30);

    for (const QJsonValue &value : connections) {
        const QJsonObject connection = value.toObject();
        const QRectF from = nodeRects.value(connection.value(QStringLiteral("from")).toString());
        const QRectF to = nodeRects.value(connection.value(QStringLiteral("to")).toString());
        const QPointF start = from.center();
        const QPointF end = to.center();
        const QColor color = connectionColor(connection.value(QStringLiteral("state")).toString());
        auto *edge = scene->addLine(QLineF(start, end), QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap));
        edge->setZValue(0);
        auto *label = scene->addText(connection.value(QStringLiteral("label")).toString());
        QFont labelFont;
        labelFont.setPointSize(7);
        labelFont.setBold(true);
        label->setFont(labelFont);
        label->setDefaultTextColor(color);
        label->setPos((start.x() + end.x()) / 2.0 - 38.0, (start.y() + end.y()) / 2.0 - 17.0);
        label->setZValue(1);
    }

    for (const QJsonValue &value : projects) {
        const QJsonObject project = value.toObject();
        const QString id = project.value(QStringLiteral("id")).toString();
        const QString name = project.value(QStringLiteral("name")).toString();
        const QString repo = project.value(QStringLiteral("repository")).toString();
        const QRectF bounds = nodeRects.value(id);
        const bool isCore = id == QStringLiteral("dak");
        auto *node = scene->addRect(bounds,
            QPen(isCore ? QColor(QStringLiteral("#FFD600")) : QColor(QStringLiteral("#555555")),
                 isCore ? 2.4 : 1.2),
            QBrush(QColor(QStringLiteral("#17191B"))));
        node->setZValue(2);

        auto *title = scene->addText(name);
        QFont titleFont;
        titleFont.setPointSize(10);
        titleFont.setBold(true);
        title->setFont(titleFont);
        title->setDefaultTextColor(isCore ? QColor(QStringLiteral("#FFD600")) : QColor(QStringLiteral("#FFFFFF")));
        title->setPos(bounds.x() + 12, bounds.y() + 9);
        title->setZValue(3);

        auto *detail = scene->addText(repo + QStringLiteral("\n") +
            project.value(QStringLiteral("maturity")).toString().toUpper());
        QFont detailFont;
        detailFont.setPointSize(7);
        detail->setFont(detailFont);
        detail->setDefaultTextColor(QColor(QStringLiteral("#B8B8B8")));
        detail->setPos(bounds.x() + 12, bounds.y() + 38);
        detail->setZValue(3);
    }
    graphLayout->addWidget(view);
    layout->addWidget(graphPanel);

    auto *linksPanel = makePanel(QStringLiteral("CONNECTION REGISTER"), page);
    auto *linksLayout = qobject_cast<QVBoxLayout *>(linksPanel->layout());
    for (const QJsonValue &value : connections) {
        const QJsonObject connection = value.toObject();
        const QString from = connection.value(QStringLiteral("from")).toString();
        const QString to = connection.value(QStringLiteral("to")).toString();
        const QString line = QStringLiteral("%1  →  %2     ·     %3     ·     %4")
            .arg(from.toUpper(), to.toUpper(),
                 connection.value(QStringLiteral("contract")).toString(),
                 connectionStateLabel(connection.value(QStringLiteral("state")).toString()));
        auto *entry = new QLabel(line, linksPanel);
        entry->setObjectName(QStringLiteral("mutedText"));
        entry->setWordWrap(true);
        entry->setToolTip(connection.value(QStringLiteral("summary")).toString());
        linksLayout->addWidget(entry);
    }
    layout->addWidget(linksPanel);

    auto *projectsPanel = makePanel(QStringLiteral("PROJECT DIRECTORY"), page);
    auto *projectGrid = new QWidget(projectsPanel);
    auto *grid = new QGridLayout(projectGrid);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(10);
    int row = 0;
    for (const QJsonValue &value : projects) {
        const QJsonObject project = value.toObject();
        const QString name = project.value(QStringLiteral("name")).toString();
        const QString repo = project.value(QStringLiteral("repository")).toString();
        auto *card = makePanel(name, projectGrid);
        auto *cardLayout = qobject_cast<QVBoxLayout *>(card->layout());
        cardLayout->addWidget(makeEyebrow(project.value(QStringLiteral("maturity")).toString().toUpper(), card));
        cardLayout->addWidget(makeValue(project.value(QStringLiteral("role")).toString(), card));
        auto *description = new QLabel(project.value(QStringLiteral("summary")).toString(), card);
        description->setWordWrap(true);
        description->setObjectName(QStringLiteral("mutedText"));
        cardLayout->addWidget(description, 1);
        auto *open = makeAction(QStringLiteral("ОТКРЫТЬ РЕПОЗИТОРИЙ ↗"), card);
        connect(open, &QPushButton::clicked, this, [repo] {
            if (trustedRepository(repo)) {
                QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/") + repo));
            }
        });
        cardLayout->addWidget(open);
        grid->addWidget(card, row / 3, row % 3);
        ++row;
    }
    qobject_cast<QVBoxLayout *>(projectsPanel->layout())->addWidget(projectGrid);
    layout->addWidget(projectsPanel);
    layout->addStretch(1);
    return wrapInScroll(page, nullptr);
}
