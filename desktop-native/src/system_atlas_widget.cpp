#include "system_atlas_widget.hpp"

#include <QBrush>
#include <QColor>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineF>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPlainTextEdit>
#include <QPolygonF>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QSizePolicy>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace {
constexpr qint64 kMaximumRoadmapBytes = 1024 * 1024;
constexpr qreal kNodeWidth = 250.0;
constexpr qreal kNodeHeight = 132.0;
constexpr qreal kColumnGap = 76.0;
constexpr qreal kRowGap = 22.0;
constexpr qreal kGraphPadding = 26.0;

const QSet<QString> kMaturityValues = {
    QStringLiteral("native_partially_verified"),
    QStringLiteral("policy_only"),
    QStringLiteral("host_only"),
    QStringLiteral("planned")
};

QColor maturityColor(const QString &maturity)
{
    if (maturity == QStringLiteral("native_partially_verified")) return QColor(QStringLiteral("#B69A2A"));
    if (maturity == QStringLiteral("host_only")) return QColor(QStringLiteral("#6C93A5"));
    if (maturity == QStringLiteral("planned")) return QColor(QStringLiteral("#666666"));
    return QColor(QStringLiteral("#858585"));
}

QFont atlasFont(int pointSize, QFont::Weight weight = QFont::Normal)
{
    QFont font(QStringLiteral("Segoe UI"));
    font.setPointSize(pointSize);
    font.setWeight(weight);
    return font;
}

QLabel *sectionLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("atlasSectionLabel"));
    return label;
}

QPlainTextEdit *readOnlyText(QWidget *parent, int minimumHeight)
{
    auto *editor = new QPlainTextEdit(parent);
    editor->setReadOnly(true);
    editor->setMinimumHeight(minimumHeight);
    editor->setMaximumHeight(minimumHeight + 20);
    editor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    return editor;
}

bool readStringArray(
    const QJsonValue &value,
    const QString &label,
    QStringList *output,
    QString *error,
    bool required)
{
    if (!value.isArray()) {
        if (required) *error = label + QStringLiteral(" must be an array.");
        return !required;
    }

    const QJsonArray array = value.toArray();
    QSet<QString> seen;
    for (const QJsonValue &entry : array) {
        if (!entry.isString() || entry.toString().trimmed().isEmpty()) {
            *error = label + QStringLiteral(" must contain non-empty strings only.");
            return false;
        }
        const QString item = entry.toString();
        if (seen.contains(item)) {
            *error = label + QStringLiteral(" contains a duplicate entry: ") + item;
            return false;
        }
        seen.insert(item);
        output->append(item);
    }
    return true;
}
}

SystemAtlasWidget::SystemAtlasWidget(const QString &repositoryRoot, QWidget *parent)
    : QWidget(parent),
      repositoryRoot_(QFileInfo(repositoryRoot).canonicalFilePath())
{
    setObjectName(QStringLiteral("systemAtlasWidget"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    if (repositoryRoot_.isEmpty()) {
        error_ = QStringLiteral("Не удалось определить корень репозитория DAK.");
        buildUnavailableUi();
        return;
    }
    if (!loadRoadmap()) {
        buildUnavailableUi();
        return;
    }

    buildUi();
    renderGraph();
}

bool SystemAtlasWidget::isValid() const noexcept
{
    return error_.isEmpty() && scene_ != nullptr && graphView_ != nullptr &&
           !domains_.isEmpty() && nodes_.size() == domains_.size();
}

QString SystemAtlasWidget::errorString() const
{
    return error_;
}

int SystemAtlasWidget::domainCount() const noexcept
{
    return domains_.size();
}

int SystemAtlasWidget::dependencyCount() const noexcept
{
    return dependencyCount_;
}

bool SystemAtlasWidget::isSafeRepositoryPath(const QString &path) const
{
    if (path.trimmed().isEmpty() || path.contains(QLatin1Char('\\')) ||
        path.contains(QChar::Null) || path.startsWith(QLatin1Char('/'))) {
        return false;
    }

    const QStringList parts = path.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    if (parts.isEmpty()) return false;
    for (const QString &part : parts) {
        if (part.isEmpty() || part == QStringLiteral(".") ||
            part == QStringLiteral("..") || part.contains(QLatin1Char(':'))) {
            return false;
        }
    }
    return true;
}

bool SystemAtlasWidget::loadRoadmap()
{
    const QString filePath = QDir(repositoryRoot_).filePath(
        QStringLiteral(".architecture/full-system-roadmap.v1.json"));
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        error_ = QStringLiteral("Не удалось открыть дорожную карту: %1").arg(file.errorString());
        return false;
    }
    if (file.size() < 2 || file.size() > kMaximumRoadmapBytes) {
        error_ = QStringLiteral("Дорожная карта пуста или превышает лимит 1 МиБ.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error_ = QStringLiteral("Некорректный JSON дорожной карты: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("schema")).toString() !=
            QStringLiteral("ivan-vhs.duckos-full-system-roadmap.v1") ||
        root.value(QStringLiteral("version")).toInt(-1) != 1) {
        error_ = QStringLiteral("Неизвестная версия контракта System Atlas.");
        return false;
    }
    roadmapUpdated_ = root.value(QStringLiteral("updated")).toString();

    const QJsonArray maturityArray = root.value(QStringLiteral("maturity_values")).toArray();
    QSet<QString> declaredMaturity;
    for (const QJsonValue &value : maturityArray) {
        if (!value.isString()) {
            error_ = QStringLiteral("maturity_values должен содержать только строки.");
            return false;
        }
        declaredMaturity.insert(value.toString());
    }
    if (declaredMaturity != kMaturityValues || maturityArray.size() != kMaturityValues.size()) {
        error_ = QStringLiteral("Набор уровней зрелости System Atlas не соответствует контракту.");
        return false;
    }

    const QJsonArray domainArray = root.value(QStringLiteral("domains")).toArray();
    if (domainArray.isEmpty()) {
        error_ = QStringLiteral("Дорожная карта не содержит доменов.");
        return false;
    }

    QSet<int> seenNumbers;
    const QRegularExpression idPattern(QStringLiteral("^[a-z][a-z0-9-]*$"));
    for (qsizetype index = 0; index < domainArray.size(); ++index) {
        const QString prefix = QStringLiteral("domains[%1]").arg(index);
        if (!domainArray.at(index).isObject()) {
            error_ = prefix + QStringLiteral(" должен быть объектом.");
            return false;
        }

        const QJsonObject object = domainArray.at(index).toObject();
        Domain domain;
        domain.id = object.value(QStringLiteral("id")).toString();
        domain.number = object.value(QStringLiteral("number")).toInt(-1);
        domain.title = object.value(QStringLiteral("title")).toString();
        domain.maturity = object.value(QStringLiteral("maturity")).toString();
        domain.currentBoundary = object.value(QStringLiteral("current_boundary")).toString();
        domain.nextGate = object.value(QStringLiteral("next_gate")).toString();

        if (!idPattern.match(domain.id).hasMatch() || domainIndex_.contains(domain.id)) {
            error_ = prefix + QStringLiteral(" содержит неверный или повторяющийся id.");
            return false;
        }
        if (domain.number < 1 || seenNumbers.contains(domain.number)) {
            error_ = prefix + QStringLiteral(" содержит неверный или повторяющийся number.");
            return false;
        }
        if (domain.title.trimmed().isEmpty() || domain.currentBoundary.trimmed().isEmpty() ||
            domain.nextGate.trimmed().isEmpty()) {
            error_ = prefix + QStringLiteral(" не содержит обязательное описание или next_gate.");
            return false;
        }
        if (!kMaturityValues.contains(domain.maturity)) {
            error_ = prefix + QStringLiteral(" содержит неизвестный уровень зрелости.");
            return false;
        }

        QString arrayError;
        if (!readStringArray(object.value(QStringLiteral("depends_on")),
                             prefix + QStringLiteral(".depends_on"),
                             &domain.dependencies, &arrayError, true) ||
            !readStringArray(object.value(QStringLiteral("current_evidence")),
                             prefix + QStringLiteral(".current_evidence"),
                             &domain.evidence, &arrayError, true) ||
            !readStringArray(object.value(QStringLiteral("verification")),
                             prefix + QStringLiteral(".verification"),
                             &domain.verification, &arrayError, true) ||
            !readStringArray(object.value(QStringLiteral("acceptance")),
                             prefix + QStringLiteral(".acceptance"),
                             &domain.acceptance, &arrayError, false)) {
            error_ = arrayError;
            return false;
        }

        for (const QString &path : domain.evidence + domain.verification) {
            if (!isSafeRepositoryPath(path)) {
                error_ = prefix + QStringLiteral(" содержит небезопасный путь: ") + path;
                return false;
            }
        }

        seenNumbers.insert(domain.number);
        domainIndex_.insert(domain.id, domains_.size());
        domains_.append(domain);
    }

    for (const Domain &domain : domains_) {
        QSet<QString> dependencies;
        for (const QString &dependency : domain.dependencies) {
            if (!domainIndex_.contains(dependency) || dependency == domain.id) {
                error_ = domain.id + QStringLiteral(" ссылается на неизвестную или самозависимую связь: ") + dependency;
                return false;
            }
            if (dependencies.contains(dependency)) {
                error_ = domain.id + QStringLiteral(" содержит повторяющуюся зависимость: ") + dependency;
                return false;
            }
            dependencies.insert(dependency);
        }
        dependencyCount_ += domain.dependencies.size();
    }

    QHash<QString, int> visitState;
    std::function<bool(const QString &)> checkCycles = [&](const QString &id) {
        const int state = visitState.value(id, 0);
        if (state == 1) return false;
        if (state == 2) return true;

        visitState.insert(id, 1);
        const Domain &domain = domains_.at(domainIndex_.value(id));
        for (const QString &dependency : domain.dependencies) {
            if (!checkCycles(dependency)) return false;
        }
        visitState.insert(id, 2);
        return true;
    };

    for (const Domain &domain : domains_) {
        if (!checkCycles(domain.id)) {
            error_ = QStringLiteral("В графе System Atlas обнаружен цикл зависимостей.");
            return false;
        }
    }

    QHash<QString, int> depthMemo;
    std::function<int(const QString &)> calculateDepth = [&](const QString &id) {
        if (depthMemo.contains(id)) return depthMemo.value(id);
        int depth = 0;
        const Domain &domain = domains_.at(domainIndex_.value(id));
        for (const QString &dependency : domain.dependencies) {
            depth = std::max(depth, calculateDepth(dependency) + 1);
        }
        depthMemo.insert(id, depth);
        return depth;
    };
    for (Domain &domain : domains_) domain.depth = calculateDepth(domain.id);

    std::sort(domains_.begin(), domains_.end(), [](const Domain &left, const Domain &right) {
        return left.number < right.number;
    });
    domainIndex_.clear();
    for (qsizetype index = 0; index < domains_.size(); ++index) {
        domainIndex_.insert(domains_.at(index).id, static_cast<int>(index));
    }
    return true;
}

void SystemAtlasWidget::buildUnavailableUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 14, 14, 14);
    auto *title = new QLabel(QStringLiteral("SYSTEM ATLAS / ROADMAP UNAVAILABLE"), this);
    title->setObjectName(QStringLiteral("atlasErrorTitle"));
    auto *detail = new QLabel(error_, this);
    detail->setObjectName(QStringLiteral("atlasMuted"));
    detail->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(detail);
}

void SystemAtlasWidget::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QWidget#systemAtlasWidget { background:#090909; color:#f4f4f4; }"
        "QFrame#atlasPanel, QTabWidget::pane { background:#101010; border:1px solid #343434; }"
        "QLabel#atlasEyebrow { color:#ffe600; font-size:9px; font-weight:700; letter-spacing:1px; }"
        "QLabel#atlasTitle { color:#ffffff; font-size:17px; font-weight:800; }"
        "QLabel#atlasMeta { color:#999999; font-size:9px; }"
        "QLabel#atlasSectionLabel { color:#b7b7b7; font-size:8px; font-weight:700; letter-spacing:1px; }"
        "QLabel#atlasErrorTitle { color:#ffe600; font-size:12px; font-weight:800; }"
        "QLabel#atlasMuted { color:#999999; font-size:10px; }"
        "QPlainTextEdit, QListWidget { background:#080808; color:#e5e5e5; border:1px solid #343434; padding:6px; font-size:10px; }"
        "QTabBar::tab { background:#171717; color:#aaaaaa; padding:8px 12px; border:1px solid #343434; }"
        "QTabBar::tab:selected { background:#25220b; color:#ffe600; border-color:#9c8800; }"
        "QPushButton { background:#171717; color:#dedede; border:1px solid #444444; padding:7px 9px; }"
        "QPushButton:hover { border-color:#ffe600; color:#ffe600; }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(9);

    auto *header = new QHBoxLayout;
    auto *headerCopy = new QVBoxLayout;
    auto *eyebrow = new QLabel(QStringLiteral("SYSTEM FABRIC / DEPENDENCY ATLAS"), this);
    eyebrow->setObjectName(QStringLiteral("atlasEyebrow"));
    auto *title = new QLabel(QStringLiteral("Система как связанная архитектура"), this);
    title->setObjectName(QStringLiteral("atlasTitle"));
    summaryLabel_ = new QLabel(this);
    summaryLabel_->setObjectName(QStringLiteral("atlasMeta"));
    headerCopy->addWidget(eyebrow);
    headerCopy->addWidget(title);
    headerCopy->addWidget(summaryLabel_);
    header->addLayout(headerCopy);
    header->addStretch(1);
    layout->addLayout(header);

    auto *body = new QHBoxLayout;
    body->setSpacing(10);
    scene_ = new QGraphicsScene(this);
    graphView_ = new QGraphicsView(scene_, this);
    graphView_->setObjectName(QStringLiteral("systemAtlasGraph"));
    graphView_->setMinimumHeight(405);
    graphView_->setMinimumWidth(0);
    graphView_->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    graphView_->setBackgroundBrush(QColor(QStringLiteral("#080808")));
    graphView_->setFrameShape(QFrame::NoFrame);
    graphView_->setDragMode(QGraphicsView::ScrollHandDrag);
    graphView_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    graphView_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    graphView_->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    body->addWidget(graphView_, 3);

    auto *inspector = new QWidget(this);
    inspector->setMinimumWidth(310);
    inspector->setMaximumWidth(420);
    auto *inspectorLayout = new QVBoxLayout(inspector);
    inspectorLayout->setContentsMargins(0, 0, 0, 0);
    inspectorLayout->setSpacing(7);

    domainTitle_ = new QLabel(QStringLiteral("Выбери домен"), inspector);
    domainTitle_->setWordWrap(true);
    domainTitle_->setObjectName(QStringLiteral("atlasTitle"));
    maturityLabel_ = new QLabel(inspector);
    maturityLabel_->setObjectName(QStringLiteral("atlasEyebrow"));
    inspectorLayout->addWidget(domainTitle_);
    inspectorLayout->addWidget(maturityLabel_);

    auto *tabs = new QTabWidget(inspector);
    tabs->setDocumentMode(true);
    tabs->setMinimumHeight(335);

    auto *overview = new QWidget(tabs);
    auto *overviewLayout = new QVBoxLayout(overview);
    overviewLayout->setContentsMargins(8, 8, 8, 8);
    overviewLayout->setSpacing(6);
    overviewLayout->addWidget(sectionLabel(QStringLiteral("CURRENT IMPLEMENTATION BOUNDARY"), overview));
    boundaryText_ = readOnlyText(overview, 98);
    overviewLayout->addWidget(boundaryText_);
    overviewLayout->addWidget(sectionLabel(QStringLiteral("NEXT TECHNICAL GATE"), overview));
    nextGateText_ = readOnlyText(overview, 88);
    overviewLayout->addWidget(nextGateText_);
    overviewLayout->addWidget(sectionLabel(QStringLiteral("ACCEPTANCE CRITERIA"), overview));
    acceptanceText_ = readOnlyText(overview, 76);
    overviewLayout->addWidget(acceptanceText_);
    tabs->addTab(overview, QStringLiteral("OVERVIEW"));

    auto *relations = new QWidget(tabs);
    auto *relationsLayout = new QVBoxLayout(relations);
    relationsLayout->setContentsMargins(8, 8, 8, 8);
    relationsLayout->addWidget(sectionLabel(QStringLiteral("DOUBLE-CLICK TO INSPECT A CONNECTED DOMAIN"), relations));
    relationsList_ = new QListWidget(relations);
    relationsLayout->addWidget(relationsList_, 1);
    tabs->addTab(relations, QStringLiteral("RELATIONS"));

    auto *evidence = new QWidget(tabs);
    auto *evidenceLayout = new QVBoxLayout(evidence);
    evidenceLayout->setContentsMargins(8, 8, 8, 8);
    evidenceLayout->addWidget(sectionLabel(QStringLiteral("SOURCE EVIDENCE · DOUBLE-CLICK TO OPEN"), evidence));
    evidenceList_ = new QListWidget(evidence);
    evidenceLayout->addWidget(evidenceList_, 1);
    evidenceLayout->addWidget(sectionLabel(QStringLiteral("VERIFICATION"), evidence));
    verificationList_ = new QListWidget(evidence);
    evidenceLayout->addWidget(verificationList_, 1);
    tabs->addTab(evidence, QStringLiteral("EVIDENCE"));

    inspectorLayout->addWidget(tabs, 1);
    body->addWidget(inspector, 2);
    layout->addLayout(body, 1);

    connect(scene_, &QGraphicsScene::selectionChanged, this, [this] { updateSelection(); });
    connect(relationsList_, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
        if (item != nullptr) selectDomain(item->data(Qt::UserRole).toString());
    });
    const auto openEvidence = [this](QListWidgetItem *item) {
        if (item != nullptr) openRepositoryPath(item->data(Qt::UserRole).toString());
    };
    connect(evidenceList_, &QListWidget::itemDoubleClicked, this, openEvidence);
    connect(verificationList_, &QListWidget::itemDoubleClicked, this, openEvidence);
}

void SystemAtlasWidget::renderGraph()
{
    if (scene_ == nullptr || domains_.isEmpty()) return;
    scene_->clear();
    nodes_.clear();
    edges_.clear();

    int maximumDepth = 0;
    for (const Domain &domain : domains_) maximumDepth = std::max(maximumDepth, domain.depth);
    QVector<QVector<int>> columns(maximumDepth + 1);
    for (qsizetype index = 0; index < domains_.size(); ++index) {
        columns[domains_.at(index).depth].append(index);
    }
    for (QVector<int> &column : columns) {
        std::sort(column.begin(), column.end(), [this](int left, int right) {
            return domains_.at(left).number < domains_.at(right).number;
        });
    }

    QHash<QString, QPointF> positions;
    qsizetype maximumRows = 1;
    for (const QVector<int> &column : columns) maximumRows = std::max(maximumRows, column.size());
    for (qsizetype columnIndex = 0; columnIndex < columns.size(); ++columnIndex) {
        const QVector<int> &column = columns.at(columnIndex);
        for (qsizetype rowIndex = 0; rowIndex < column.size(); ++rowIndex) {
            const qreal x = kGraphPadding + static_cast<qreal>(columnIndex) * (kNodeWidth + kColumnGap);
            const qreal y = kGraphPadding + static_cast<qreal>(rowIndex) * (kNodeHeight + kRowGap);
            positions.insert(domains_.at(column.at(rowIndex)).id, QPointF(x, y));
        }
    }

    for (const Domain &domain : domains_) {
        const QPointF targetPosition = positions.value(domain.id);
        const qreal targetMid = targetPosition.y() + kNodeHeight / 2.0;
        for (const QString &dependency : domain.dependencies) {
            const QPointF sourcePosition = positions.value(dependency);
            const qreal sourceMid = sourcePosition.y() + kNodeHeight / 2.0;
            const QPointF start(sourcePosition.x() + kNodeWidth, sourceMid);
            const QPointF finish(targetPosition.x(), targetMid);
            QPainterPath path(start);
            path.cubicTo(
                QPointF(start.x() + 34.0, start.y()),
                QPointF(finish.x() - 34.0, finish.y()),
                finish);
            auto *pathItem = scene_->addPath(path, QPen(QColor(QStringLiteral("#515151")), 1.5));
            pathItem->setZValue(0.0);

            QPolygonF arrowPolygon;
            arrowPolygon << finish
                         << QPointF(finish.x() - 9.0, finish.y() - 5.0)
                         << QPointF(finish.x() - 9.0, finish.y() + 5.0);
            auto *arrowItem = scene_->addPolygon(
                arrowPolygon, QPen(Qt::NoPen), QBrush(QColor(QStringLiteral("#777777"))));
            arrowItem->setZValue(0.5);
            edges_.append({dependency, domain.id, pathItem, arrowItem});
        }
    }

    for (const Domain &domain : domains_) {
        const QPointF position = positions.value(domain.id);
        auto *node = new QGraphicsRectItem(QRectF(0.0, 0.0, kNodeWidth, kNodeHeight));
        node->setPos(position);
        node->setBrush(QBrush(QColor(QStringLiteral("#171717"))));
        QPen border(maturityColor(domain.maturity));
        border.setWidthF(1.5);
        if (domain.maturity == QStringLiteral("planned")) border.setStyle(Qt::DashLine);
        node->setPen(border);
        node->setFlag(QGraphicsItem::ItemIsSelectable, true);
        node->setFlag(QGraphicsItem::ItemIsFocusable, true);
        node->setData(0, domain.id);
        node->setZValue(2.0);
        scene_->addItem(node);

        auto *number = new QGraphicsTextItem(QStringLiteral("%1").arg(domain.number, 2, 10, QLatin1Char('0')), node);
        number->setDefaultTextColor(QColor(QStringLiteral("#ffe600")));
        number->setFont(atlasFont(8, QFont::DemiBold));
        number->setPos(12.0, 8.0);

        auto *title = new QGraphicsTextItem(domain.title, node);
        title->setDefaultTextColor(QColor(QStringLiteral("#f2f2f2")));
        title->setFont(atlasFont(10, QFont::DemiBold));
        title->setTextWidth(kNodeWidth - 24.0);
        title->setPos(12.0, 31.0);

        auto *status = new QGraphicsTextItem(maturityLabel(domain.maturity), node);
        status->setDefaultTextColor(QColor(QStringLiteral("#b7b7b7")));
        status->setFont(atlasFont(7, QFont::Medium));
        status->setTextWidth(kNodeWidth - 24.0);
        status->setPos(12.0, 105.0);

        node->setToolTip(domain.title + QStringLiteral("\n") + maturityLabel(domain.maturity));
        nodes_.insert(domain.id, node);
    }

    const QRectF bounds = scene_->itemsBoundingRect().adjusted(-18.0, -18.0, 18.0, 18.0);
    scene_->setSceneRect(bounds);
    summaryLabel_->setText(
        QStringLiteral("%1 DOMAINS  /  %2 DEPENDENCY LINKS  /  ROADMAP SNAPSHOT %3")
            .arg(domains_.size())
            .arg(dependencyCount_)
            .arg(roadmapUpdated_.isEmpty() ? QStringLiteral("UNDATED") : roadmapUpdated_));
    if (!domains_.isEmpty()) selectDomain(domains_.first().id);
}

void SystemAtlasWidget::updateSelection()
{
    if (scene_ == nullptr) return;
    const QList<QGraphicsItem *> selected = scene_->selectedItems();
    if (selected.isEmpty()) return;
    const QString id = selected.first()->data(0).toString();
    const Domain *domain = findDomain(id);
    if (domain == nullptr) return;

    updateInspector(*domain);
    updateHighlighting(id);
}

void SystemAtlasWidget::selectDomain(const QString &domainId)
{
    QGraphicsRectItem *node = nodes_.value(domainId, nullptr);
    if (node == nullptr || scene_ == nullptr) return;
    scene_->clearSelection();
    node->setSelected(true);
    graphView_->ensureVisible(node, 24, 24);
}

void SystemAtlasWidget::updateInspector(const Domain &domain)
{
    domainTitle_->setText(domain.title);
    maturityLabel_->setText(maturityLabel(domain.maturity));
    maturityLabel_->setStyleSheet(QStringLiteral("color:%1; font-weight:700;").arg(maturityColor(domain.maturity).name()));
    boundaryText_->setPlainText(domain.currentBoundary);
    nextGateText_->setPlainText(domain.nextGate);
    acceptanceText_->setPlainText(domain.acceptance.join(QStringLiteral("\n")));

    relationsList_->clear();
    for (const QString &dependency : domain.dependencies) {
        const Domain *related = findDomain(dependency);
        if (related == nullptr) continue;
        auto *item = new QListWidgetItem(
            QStringLiteral("↑  DEPENDS ON  /  %1").arg(related->title), relationsList_);
        item->setData(Qt::UserRole, dependency);
    }
    for (const Domain &candidate : domains_) {
        if (!candidate.dependencies.contains(domain.id)) continue;
        auto *item = new QListWidgetItem(
            QStringLiteral("↓  USED BY  /  %1").arg(candidate.title), relationsList_);
        item->setData(Qt::UserRole, candidate.id);
    }

    const auto fillPaths = [](QListWidget *list, const QStringList &paths) {
        list->clear();
        for (const QString &path : paths) {
            auto *item = new QListWidgetItem(path, list);
            item->setData(Qt::UserRole, path);
        }
    };
    fillPaths(evidenceList_, domain.evidence);
    fillPaths(verificationList_, domain.verification);
}

void SystemAtlasWidget::updateHighlighting(const QString &selectedId)
{
    QSet<QString> related;
    std::function<void(const QString &)> collectAncestors = [&](const QString &id) {
        const Domain *domain = findDomain(id);
        if (domain == nullptr) return;
        for (const QString &dependency : domain->dependencies) {
            if (related.contains(dependency)) continue;
            related.insert(dependency);
            collectAncestors(dependency);
        }
    };
    std::function<void(const QString &)> collectDescendants = [&](const QString &id) {
        for (const Domain &candidate : domains_) {
            if (candidate.dependencies.contains(id) && !related.contains(candidate.id)) {
                related.insert(candidate.id);
                collectDescendants(candidate.id);
            }
        }
    };
    related.insert(selectedId);
    collectAncestors(selectedId);
    collectDescendants(selectedId);

    for (auto iterator = nodes_.begin(); iterator != nodes_.end(); ++iterator) {
        const QString id = iterator.key();
        QGraphicsRectItem *node = iterator.value();
        const bool active = related.contains(id);
        const bool selected = id == selectedId;
        node->setOpacity(active ? 1.0 : 0.24);
        QPen pen(maturityColor(findDomain(id)->maturity));
        pen.setWidthF(selected ? 2.6 : (active ? 1.7 : 1.0));
        if (findDomain(id)->maturity == QStringLiteral("planned")) pen.setStyle(Qt::DashLine);
        if (selected) pen.setColor(QColor(QStringLiteral("#ffe600")));
        node->setPen(pen);
        node->setBrush(QBrush(selected ? QColor(QStringLiteral("#25210b")) : QColor(QStringLiteral("#171717"))));
    }

    for (const EdgeItem &edge : edges_) {
        const bool active = related.contains(edge.from) && related.contains(edge.to);
        edge.path->setPen(QPen(
            active ? QColor(QStringLiteral("#ffe600")) : QColor(QStringLiteral("#515151")),
            active ? 2.4 : 1.2));
        edge.path->setOpacity(active ? 1.0 : 0.24);
        edge.arrow->setBrush(QBrush(
            active ? QColor(QStringLiteral("#ffe600")) : QColor(QStringLiteral("#777777"))));
        edge.arrow->setOpacity(active ? 1.0 : 0.24);
    }
}

void SystemAtlasWidget::openRepositoryPath(const QString &path)
{
    if (!isSafeRepositoryPath(path)) return;
    const QString encodedPath = QString::fromLatin1(
        QUrl::toPercentEncoding(path, QByteArray("/")));
    const QUrl target(QStringLiteral("https://github.com/Ivan-VHS/DAK/blob/main/%1").arg(encodedPath));
    QDesktopServices::openUrl(target);
}

QString SystemAtlasWidget::maturityLabel(const QString &maturity) const
{
    if (maturity == QStringLiteral("native_partially_verified")) return QStringLiteral("ЧАСТИЧНО ВЕРИФИЦИРОВАНО");
    if (maturity == QStringLiteral("policy_only")) return QStringLiteral("ТОЛЬКО POLICY");
    if (maturity == QStringLiteral("host_only")) return QStringLiteral("HOST ONLY");
    if (maturity == QStringLiteral("planned")) return QStringLiteral("ЗАПЛАНИРОВАНО");
    return QStringLiteral("НЕИЗВЕСТНО");
}

const SystemAtlasWidget::Domain *SystemAtlasWidget::findDomain(const QString &domainId) const
{
    const auto found = domainIndex_.constFind(domainId);
    if (found == domainIndex_.cend()) return nullptr;
    return &domains_.at(found.value());
}
